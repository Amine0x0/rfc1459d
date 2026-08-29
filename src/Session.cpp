#include "../includes/Session.hpp"

Session::Session() : _raw_buffer(""), _reg_flags(0) {}

Session::~Session() {}

void Session::setPassDone() {
    _reg_flags.set(IDX_PASS);
}

void Session::setNickDone() {
    _reg_flags.set(IDX_NICK);
}

void Session::setUserDone() {
    _reg_flags.set(IDX_USER);
}

bool Session::isRegistered() const {
    return _reg_flags.count() == PassCondition;
}

std::string& Session::getBuffer() {
    return _raw_buffer;
}

void Session::appendBuffer(const std::string& data) {
    _raw_buffer.append(data);
}

void Session::clearBuffer() {
    _raw_buffer.clear();
}