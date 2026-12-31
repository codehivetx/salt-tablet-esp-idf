// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

#include <thread>
#include <iostream>


void serverThread() {
    std::cout << "S: Hi this is the server." << std::endl;

    std::cout << "S: bye." << std::endl;
}

void clientThread() {
    std::cout << "C: Hi this is the client." << std::endl;

    std::cout << "C: bye." << std::endl;

}


// Threaded integration test linking the melh client and server libraries.
int main(int argc, const char **argv) {
    std::thread s(serverThread);
    std::thread c(clientThread);
    
    s.join();
    c.join();

    return 0;
}