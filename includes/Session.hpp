#ifndef SESSION_HPP
#define SESSION_HPP

#include <string>
#include <bitset>

class Session {
    private:
        std::string _raw_buffer;
        
        static const size_t IDX_PASS = 0;
        static const size_t IDX_NICK = 1;
        static const size_t IDX_USER = 2;
        static const size_t PassCondition = 3;

        std::string _nickname;
        std::string _username;
        std::string _realname;

        std::bitset<PassCondition> _reg_flags;

    public:
        Session();
        ~Session();

        void setPassDone();
        void setNickDone();
        void setUserDone();
        bool isRegistered() const;

        std::string& getBuffer();
        void appendBuffer(const std::string& data);
        void clearBuffer();

        void setNick(const std::string& nick) { _nickname = nick; }
        const std::string& getNick() const { return _nickname; }
        void setUser(const std::string& user, const std::string& real) { _username = user; _realname = real; }
        const std::string& getUser() const { return _username; }
};

#endif