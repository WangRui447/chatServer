#pragma once

#include <mymuduo/EventLoop.h>
#include <mymuduo/TcpServer.h>
// #include <muduo/net/TcpServer.h>
// #include <muduo/net/EventLoop.h>
// using namespace muduo;
// using namespace muduo::net;
class ChatServer
{
public:
  //初始化聊天服务器对象
  ChatServer(EventLoop* loop, 
            const InetAddress &listenAddr, 
            const std::string &nameArg);
  //启动服务
  ~ChatServer()=default;
  void start();
private:
  //链接事件回调
  void onConnection(const TcpConnectionPtr&);
  //消息回调
  void onMessage(const TcpConnectionPtr&, Buffer* buffer, Timestamp);
  TcpServer server_;
  EventLoop *loop_;
};