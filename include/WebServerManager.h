#pragma once

class WebServerManager {
   public:
    static void run();
    static void stop();
    static bool isRunning();
};
