#include "chatserver.hpp"
#include "chatservice.hpp"
#include "string"
#include "json.hpp"
// #include <mymuduo/Logger.h>
using json = nlohmann::json;

ChatServer::ChatServer(EventLoop *loop,
                       const InetAddress &listenAddr,
                       const std::string &nameArg) : server_(loop, listenAddr, nameArg),
                                                     loop_(loop)
{
  server_.setConnectionCallback([this](const TcpConnectionPtr &conn)
                                { onConnection(conn); });

  server_.setMessageCallback([this](const TcpConnectionPtr &conn, Buffer *buffer, Timestamp tmstamp)
                             { onMessage(conn, buffer, tmstamp); });

  server_.setThreadNum(4);
}
// 启动服务
void ChatServer::start()
{
  server_.start();
}

// 链接事件回调
void ChatServer::onConnection(const TcpConnectionPtr &conn)
{
  if (!conn->connected())
  {
    ChatService::GetInstance().clientCloseException(conn);
    conn->shutdown();
  }
}
// 消息回调
void ChatServer::onMessage(const TcpConnectionPtr &conn, Buffer *buffer, Timestamp tmstamp)
{
  std::string jsBuf = buffer->retrieveAllAsString();
  // LOG_INFO("received info : %s", jsBuf.data());
  json js = json::parse(jsBuf);
  // LOG_INFO("decode js finished");
  MsgHandler msgHandler = ChatService::GetInstance().getHandler(js["msgId"].get<int>());
  // LOG_INFO("GetInstance js finished");
  // 回调消息绑定好的事件处理器， 来执行相应的业务处理
  msgHandler(conn, js, tmstamp);
  // 通过js["msgid"] 获取 --> handler
  //  LOG_INFO("msgHandler js finished");
}