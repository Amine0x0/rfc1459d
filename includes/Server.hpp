#ifndef SERVER_HPP
#define SERVER_HPP

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <poll.h>
#include "../includes/Tooling.hpp"
#include "../includes/Session.hpp"
#include "../includes/MasterControlFlags.hpp"


class Server{
    private:
        enum ServerMsg{
            INIT_MSG,
            DESTRUCTION_MSG,
            RUNNING_MSG,
        };

        struct State{

        };

        int _listen_fd;
        std::vector<struct pollfd> _fds;
        std::map<int, Session> _sessions;

    public:
        Server();
        ~Server();

        void ServerLog(const ServerMsg msg);
        #if DEV_MODE
            void ServerStatsDbg() const;
            void QuitServerDump() const;
        #endif

        State run();
};

#endif