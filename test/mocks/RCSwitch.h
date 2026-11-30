#pragma once
#include <vector>
#include <string>

// Minimal RCSwitch mock — records every send() call.
class RCSwitch {
public:
    struct SendCall { std::string code; };
    std::vector<SendCall> sent;

    RCSwitch() {}
    void enableTransmit(int /*pin*/)    {}
    void setPulseLength(int /*len*/)    {}
    void setProtocol(int /*protocol*/)  {}
    void setRepeatTransmit(int /*n*/)   {}
    void send(const char* code)         { sent.push_back({code}); }
    bool available()                    { return false; }

    void reset() { sent.clear(); }
};
