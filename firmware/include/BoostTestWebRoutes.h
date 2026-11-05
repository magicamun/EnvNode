// EnvNode: see repository LICENSE.
#pragma once
#include <WebServer.h>
#include "IWebRoutes.h"
#include "IWebPagePresenter.h"
#include "BoostTestController.h"
namespace EnvNode {
class BoostTestWebRoutes : public IWebRoutes {
public:
    BoostTestWebRoutes(WebServer& server,IWebPagePresenter& pages,BoostTestController& controller)
        : server_(server),pages_(pages),controller_(controller) {}
    void registerRoutes(WebServer&) override;
private:
    void page(int status=200,const char* message=nullptr);
    void start();
    WebServer& server_;IWebPagePresenter& pages_;BoostTestController& controller_;
};
}
