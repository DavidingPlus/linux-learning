#ifndef _PRINTPLUGIN_H_
#define _PRINTPLUGIN_H_


class PrintPlugin
{

public:

    virtual ~PrintPlugin() {}

    virtual void help() const = 0;

    virtual void print() const = 0;

    virtual int id() const = 0;
};


#endif
