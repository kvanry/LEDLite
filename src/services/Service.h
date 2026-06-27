#ifndef SERVICE_H
#define SERVICE_H

#include <string>

class Service {
public:
    virtual ~Service() = default;
    virtual bool begin() = 0;
    virtual void loop() {}
    virtual const char* getName() const = 0;
};

#endif // SERVICE_H
