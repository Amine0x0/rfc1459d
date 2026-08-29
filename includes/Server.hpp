#ifndef SERVER_HPP
#define SERVER_HPP

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <ctime>
#include <poll.h>
#include "../includes/Tooling.hpp"
#include "../includes/Session.hpp"
#include "../includes/MasterControlFlags.hpp"
#include "../includes/PacketDecoder.hpp"


class Server{
    private:
        enum ServerMsg{
            INIT_MSG,
            DESTRUCTION_MSG,
            RUNNING_MSG,
        };

        struct Metadata{
            size_t _active_connections;
            time_t start_time; 
            time_t uptime;
            std::string _servername;
            int port;
        };

        int _listen_fd;
        Metadata _metadata;
        std::vector<struct pollfd> _fds;
        std::map<int, Session> _sessions;

        typedef bool (Server::*ServerRoutine)();
        std::vector<ServerRoutine> _function_pool;

        bool setupSocket();
        bool setupSocketOptions();
        bool setupNonBlocking();
        bool setupBind();
        bool setupListen();
        bool setupPoll();
        bool runFunctionPool();

        void handleNewConnection();
        void handleClientData(size_t &i);

        void executeCommand(int client_fd, const PacketDecoder& decoder);
    public:
        Server();
        ~Server();

        void ServerLog(const ServerMsg msg);
        #if DEV_MODE
            void ServerStatsDbg() const;
            void QuitServerDump() const;
        #endif

        Metadata run();
};

#endif