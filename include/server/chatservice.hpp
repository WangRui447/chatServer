#pragma once

#include <mymuduo/TcpConnection.h>
#include <unordered_map>
#include <functional>
#include <shared_mutex>
#include "json.hpp"
#include "UserModel.hpp"
#include "OfflineMsgModel.hpp"
#include "friendModel.hpp"
#include "groupModel.hpp"
#include "redis.hpp"
using json = nlohmann::json;

// 表示处理消息的事件回调方法类型
using MsgHandler = std::function<void(const TcpConnectionPtr& conn, json &js, Timestamp& time)>;

//聊天服务业务类
class ChatService
{
public:
  //获取单例对象的接口函数
  static ChatService& GetInstance();
  //处理连接
  void login(const TcpConnectionPtr&, json &, Timestamp time);
  void logout(const TcpConnectionPtr&, json &, Timestamp time);
  //处理业务
  void reg(const TcpConnectionPtr&, json &, Timestamp time);
  //获取消息对应的处理器
  MsgHandler getHandler(int msgId);

  void oneChat(const TcpConnectionPtr&, json &, Timestamp time);

  //添加好友处理
  void addFriend(const TcpConnectionPtr&, json &, Timestamp time);

  //创建群组
  void createGroup(const TcpConnectionPtr&, json &, Timestamp time);

  //加入群组
  void addGroup(const TcpConnectionPtr&, json &, Timestamp time);

  //组聊天
  void groupChat(const TcpConnectionPtr&, json &, Timestamp time);
  void clientCloseException(const TcpConnectionPtr&);

  void HandleRedisSubscribeMessage(int, const std::string&);

  //服务器异常业务重置方法
  void reset();
private:
  ChatService();
  ~ChatService() {}
  //存储消息id和其对应的业务处理方法
  using UserConnMap = std::unordered_map<int, TcpConnectionPtr>;
  std::unordered_map<int, MsgHandler> msgHandlerMap_;
  
  std::shared_mutex connMutex_;
  UserConnMap userConnMap_;

  UserModel userModel_;
  OfflineMsgModel offlineMsgModel_;
  FriendModel friendModel_;
  GroupModel groupModel_;
  Redis redis_;
};