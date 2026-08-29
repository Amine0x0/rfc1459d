#include "../includes/Server.hpp"
#include "../includes/Tooling.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <unistd.h>

Server::Server() {
    PrintAsciiBanner();
    this->_metadata.start_time = std::time(NULL);
    this->_metadata.port = 6667;
    this->_metadata._active_connections = 0;
    this->_metadata._servername = "DebugServer";
    this->_listen_fd = -1;

    _function_pool.push_back(&Server::setupSocket);
    _function_pool.push_back(&Server::setupSocketOptions);
    _function_pool.push_back(&Server::setupNonBlocking);
    _function_pool.push_back(&Server::setupBind);
    _function_pool.push_back(&Server::setupListen);
    _function_pool.push_back(&Server::setupPoll);

    if (runFunctionPool()) {
        ServerLog(Server::INIT_MSG);
    } else {
        tooling::PrettyLog(LOG_ERROR, "[IRC] Fatal: Server initialization failed.");
    }
}

Server::~Server(){
    for (size_t i = 0; i < this->_fds.size(); ++i) {
        if (this->_fds[i].fd >= 0) {
            close(this->_fds[i].fd);
        }
    }
    ServerLog(Server::DESTRUCTION_MSG);
}

bool Server::setupSocket() {
    tooling::PrettyLog(LOG_INFO, "setting up socket with [AF_INET] [SOCK_STREAM]...");
    this->_listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    return (this->_listen_fd >= 0);
}

bool Server::setupSocketOptions() {
    tooling::PrettyLog(LOG_INFO, "setting up socket options [opt = 1]");
    int opt = 1;
    return (setsockopt(this->_listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == 0);
}

bool Server::setupNonBlocking() {
    tooling::PrettyLog(LOG_INFO, "enabling NonBlocking");
    return (fcntl(this->_listen_fd, F_SETFL, O_NONBLOCK) >= 0);
}

bool Server::setupBind() {
    std::stringstream ss;
    ss << "binding port " << this->_metadata.port;
    tooling::PrettyLog(LOG_INFO, ss.str());
    
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(this->_metadata.port);

    return (bind(this->_listen_fd, (struct sockaddr*)&address, sizeof(address)) >= 0);
}

bool Server::setupListen() {
    tooling::PrettyLog(LOG_INFO, "calling listen() syscall");
    return (listen(this->_listen_fd, SOMAXCONN) >= 0);
}

bool Server::setupPoll() {
    tooling::PrettyLog(LOG_INFO, "setting up Poll");
    struct pollfd pfd;
    pfd.fd = this->_listen_fd;
    pfd.events = POLLIN;
    pfd.revents = 0;
    this->_fds.push_back(pfd);
    return true;
}

bool Server::runFunctionPool() {
    tooling::PrettyLog(LOG_INFO, "running function pool");
    for (std::vector<ServerRoutine>::iterator it = _function_pool.begin(); it != _function_pool.end(); ++it) {
        if (!(this->**it)()) {
            return false;
        }
    }
    if (this->_listen_fd < 0 || this->_fds.empty()) {
        return false;
    }
    return true;
}

void Server::ServerLog(const Server::ServerMsg msg){
    switch(msg){
        case Server::INIT_MSG:
            tooling::PrettyLog(LOG_INFO, "[IRC] Server initialized."); 
            break;
        case Server::DESTRUCTION_MSG:
            tooling::PrettyLog(LOG_INFO, "[IRC] Server Ressources deallocated.");
            #if DEV_MODE
                QuitServerDump();
            #endif
            break;
        case Server::RUNNING_MSG:
            tooling::PrettyLog(LOG_SUCCESS, "[IRC] Server is listening...");
            #if DEV_MODE
                ServerStatsDbg();
            #endif
            break;
        default:
            tooling::PrettyLog(LOG_ERROR, "unknown logs from server");
            break;
    }
}

Server::Metadata Server::run(){
    ServerLog(Server::RUNNING_MSG);

    while (true) {
        int activity = poll(&this->_fds[0], this->_fds.size(), -1);

        if (activity < 0) {
            break;
        }

        if (activity == 0) continue;

        for (size_t i = 0; i < this->_fds.size(); ++i) {
            if (this->_fds[i].revents & POLLIN) {
                if (this->_fds[i].fd == this->_listen_fd) {
                    handleNewConnection();
                } else {
                    handleClientData(i);
                }
            }
        }
    }

    this->_metadata._active_connections = this->_sessions.size();
    return this->_metadata;
}

void Server::handleNewConnection() {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    int client_fd = accept(this->_listen_fd, (struct sockaddr*)&client_addr, &client_len);
    
    if (client_fd >= 0) {
        fcntl(client_fd, F_SETFL, O_NONBLOCK);
        
        struct pollfd client_pfd;
        client_pfd.fd = client_fd;
        client_pfd.events = POLLIN;
        client_pfd.revents = 0;
        this->_fds.push_back(client_pfd);
        
        this->_sessions[client_fd] = Session();
        tooling::PrettyLog(LOG_SUCCESS, "[IRC] New client connected.");
    }
}

void Server::handleClientData(size_t &i) {
    int client_fd = this->_fds[i].fd;
    char buffer[512];
    
    int bytes_read = recv(client_fd, buffer, sizeof(buffer) - 1, 0);

    if (bytes_read <= 0) {
        close(client_fd);
        this->_sessions.erase(client_fd);
        this->_fds.erase(this->_fds.begin() + i);
        --i;
        tooling::PrettyLog(LOG_INFO, "[IRC] Client disconnected.");
    } else {
        buffer[bytes_read] = '\0';
        
        Session& session = this->_sessions[client_fd];
        session.appendBuffer(buffer);

        std::string& raw_buff = session.getBuffer();
        size_t pos;
        while ((pos = raw_buff.find("\r\n")) != std::string::npos) {
            std::string line = raw_buff.substr(0, pos);
            raw_buff.erase(0, pos + 2);

            PacketDecoder decoder(line);
            
            std::stringstream ss;
            ss << "[IRC] Cmd: " << decoder.getCommand() << " | Params: " << decoder.getParams().size();
            tooling::PrettyLog(LOG_INFO, ss.str());

            executeCommand(client_fd, decoder);
        }
    }
}

void Server::executeCommand(int client_fd, const PacketDecoder& decoder) {
    const std::string& cmd = decoder.getCommand();
    Session& session = this->_sessions[client_fd];

    if (cmd == "PASS") {
        if (!decoder.getParams().empty()) {
            session.setPassDone();
            tooling::PrettyLog(LOG_INFO, "[IRC] PASS command received.");
        }
    } 
    else if (cmd == "NICK") {
        if (decoder.getParams().empty()) return;
        std::string new_nick = decoder.getParams()[0];

        for (std::map<int, Session>::iterator it = _sessions.begin(); it != _sessions.end(); ++it) {
            if (it->second.getNick() == new_nick) {
                std::string err = ":" + _metadata._servername + " 433 * " + new_nick + " :Nickname is already in use\r\n";
                send(client_fd, err.c_str(), err.length(), 0);
                return;
            }
        }

        session.setNick(new_nick);
        session.setNickDone();
        tooling::PrettyLog(LOG_INFO, "[IRC] NICK set to: " + new_nick);
    } 
    else if (cmd == "USER") {
        if (decoder.getParams().size() < 4) return;
        session.setUser(decoder.getParams()[0], decoder.getParams()[3]);
        session.setUserDone();
        tooling::PrettyLog(LOG_INFO, "[IRC] USER command received.");
    } 
    else if (cmd == "PING") {
        std::string response = "PONG :" + (decoder.getParams().empty() ? _metadata._servername : decoder.getParams()[0]) + "\r\n";
        send(client_fd, response.c_str(), response.length(), 0);
        return;
    } 
    else {
        if (!session.isRegistered()) {
            std::string err = ":" + _metadata._servername + " 451 :You have not registered\r\n";
            send(client_fd, err.c_str(), err.length(), 0);
            return;
        }

        if (cmd == "PRIVMSG") {
            tooling::PrettyLog(LOG_SUCCESS, "[IRC] PRIVMSG received.");
        }
    }

    if (session.isRegistered() && session.getBuffer().find("WELCOME_SENT") == std::string::npos) {
        std::string nick = session.getNick();
        std::string welcome = ":" + _metadata._servername + " 001 " + nick + " :Welcome to the Internet Relay Network " + nick + "\r\n" +
                              ":" + _metadata._servername + " 002 " + nick + " :Your host is " + _metadata._servername + ", running version 1.0\r\n" +
                              ":" + _metadata._servername + " 003 " + nick + " :This server was created 2026\r\n" +
                              ":" + _metadata._servername + " 004 " + nick + " " + _metadata._servername + " 1.0 o o\r\n";
        send(client_fd, welcome.c_str(), welcome.length(), 0);
        tooling::PrettyLog(LOG_SUCCESS, "[IRC] Sent welcome burst to " + nick);
    }
}

#if DEV_MODE
void Server::QuitServerDump() const{
    tooling::PrettyLog(LOG_DEV,"[DEV]---dumping Server State before leaving---");
    return ;
}

void Server::ServerStatsDbg() const {
    time_t current_uptime = std::time(NULL) - this->_metadata.start_time;

    std::tm* timeinfo = std::localtime(&this->_metadata.start_time);
    
    std::string time_str = std::asctime(timeinfo);
    
    if (!time_str.empty() && time_str[time_str.length() - 1] == '\n') {
        time_str.erase(time_str.length() - 1);
    }

    tooling::PrettyLog(LOG_DEV, "[DEV] --- Server Stat Dump ---");
    
    std::stringstream ss1, ss2, ss3, ss4, ss5;
    ss1 << "port: " << this->_metadata.port;
    ss2 << "server started at: " << time_str;
    ss3 << "uptime: " << current_uptime << " seconds";
    ss4 << "active connections: " << this->_metadata._active_connections << " connections.";
    ss5 << "server name: " << "[" << this->_metadata._servername << "]";

    tooling::PrettyLog(LOG_DEV, ss1.str());
    tooling::PrettyLog(LOG_DEV, ss2.str());
    tooling::PrettyLog(LOG_DEV, ss3.str());
    tooling::PrettyLog(LOG_DEV, ss4.str());
    tooling::PrettyLog(LOG_DEV, ss5.str());
}
#endif