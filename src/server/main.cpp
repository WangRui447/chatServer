#include "chatserver.hpp"
#include "chatservice.hpp"
#include <iostream>
#include <signal.h>

void resetHandler(int)
{
  // 处理服务器ctrl+c结束后，种植user的状态信息
  ChatService::GetInstance().reset();
  exit(0);
}

int main(int argc, char *argv[])
{
  if (argc < 3)
  {
    cerr << "command invalid! example: ./ChatServer 127.0.0.1 6000" << endl;
    exit(-1);
  }

  char* ip = argv[1];
  uint16_t port = atoi(argv[2]);

  signal(SIGINT, resetHandler);
  EventLoop loop;
  InetAddress addr(port, ip);
  ChatServer server(&loop, addr, "ChatServer");
  server.start();
  loop.loop();
  // ChatService& service = ChatService::GetInstance();
  // ChatService& service2 = ChatService::GetInstance();
  // std::cout << "addr 1: " << &service << std::endl;
  // std::cout << "addr 2: " << &service2 << std::endl;
  return 0;
}