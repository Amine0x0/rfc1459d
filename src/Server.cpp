#include "../includes/Server.hpp"
#include "../includes/Tooling.hpp"

Server::Server() {
    PrintAsciiBanner();
    this->_metadata.start_time = std::time(NULL);
    this->_metadata.port = 6667;
    this->_metadata._active_connections = 0;
    this->_metadata._servername = "DebugServer";
    ServerLog(Server::INIT_MSG);
}

Server::~Server(){
    ServerLog(Server::DESTRUCTION_MSG);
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
            tooling::PrettyLog(LOG_SUCCESS, "[IRC] Server is running...");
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
    this->_metadata._active_connections = this->_sessions.size();
    ServerLog(Server::RUNNING_MSG);
    return this->_metadata;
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
    ss4 << "active connections: " << this->_metadata._active_connections;
    ss5 << "server name: " << this->_metadata._servername;

    tooling::PrettyLog(LOG_DEV, ss1.str());
    tooling::PrettyLog(LOG_DEV, ss2.str());
    tooling::PrettyLog(LOG_DEV, ss3.str());
    tooling::PrettyLog(LOG_DEV, ss4.str());
    tooling::PrettyLog(LOG_DEV, ss5.str());
}
#endif