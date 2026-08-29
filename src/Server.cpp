#include "../includes/Server.hpp"
#include "../includes/Tooling.hpp"

Server::Server(){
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

Server::State Server::run(){
    State s;
    ServerLog(Server::RUNNING_MSG);
    return s;
}

#if DEV_MODE
void Server::QuitServerDump() const{
    std::cout << "[DEV]---dumping Server State before leaving---" << std::endl;
    return;
}

void Server::ServerStatsDbg() const{
    std::cout << "[DEV]---Server Stat Dump---" << std::endl;
    return ;
}
#endif