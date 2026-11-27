#pragma once

class LightRelay {
public:
    bool Begin();
    bool Set(bool on);
    bool Ready() const { return ready_; }
    bool On() const { return on_; }

private:
    bool ready_ = false;
    bool on_ = false;
};
