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
        static const size_t TOTAL_FLAGS = 3;

        std::bitset<TOTAL_FLAGS> _reg_flags;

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
};

#endif