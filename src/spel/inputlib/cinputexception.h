// What the input library throws. The class name is original (its run-time type information is in
// the program); the other names are ours.
#ifndef CINPUTEXCEPTION_H
#define CINPUTEXCEPTION_H

#include <exception>
#include <string>

#include "../davisupportlib/format.h"

// VTABLE: SPEL 0x004e1468
class CInputException : public std::exception
{
public:
    CInputException(const std::string& message); // 0x004b4980

    const std::string& GetText() const { return m_message; }
    std::string m_message;
};

// What the compiler writes for a throw of CInputException.
// GLOBAL: SPEL 0x004ebb80
// _TI2?AVCInputException@@

// The message has the path and the line of the original source.
#define THROW_INPUT(source, line, message)                                                         \
    throw CInputException(FormatString("Input exception in: %s (%d)\n", source, line) + message)

#endif
