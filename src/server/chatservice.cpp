#include "chatservice.hpp"
#include "public.hpp"
#include "friendModel.hpp"
#include "unordered_map"
// #include <mymuduo/Logger.h>
ChatService &ChatService::GetInstance()
{
  static ChatService service;
  return service;
}

ChatService::ChatService() : msgHandlerMap_{
                                 {static_cast<int32_t>(EnMsgType::LOGIN_MSG),
                                  [this](const TcpConnectionPtr &conn, json &js, Timestamp &time)
                                  {
                                    login(conn, js, time);
                                  }},
                                 {static_cast<int32_t>(EnMsgType::REG_MSG),
                                  [this](const TcpConnectionPtr &conn, json &js, Timestamp &time)
                                  {
                                    reg(conn, js, time);
                                  }},
                                 {static_cast<int32_t>(EnMsgType::ONE_CHAT_MSG),
                                  [this](const TcpConnectionPtr &conn, json &js, Timestamp &time)
                                  {
                                    oneChat(conn, js, time);
                                  }},
                                 {static_cast<int32_t>(EnMsgType::ADD_FRIEND_MSG),
                                  [this](const TcpConnectionPtr &conn, json &js, Timestamp &time)
                                  {
                                    addFriend(conn, js, time);
                                  }},
                                 {static_cast<int32_t>(EnMsgType::CREATE_GROUP_MSG),
                                  [this](const TcpConnectionPtr &conn, json &js, Timestamp &time)
                                  {
                                    createGroup(conn, js, time);
                                  }},
                                 {static_cast<int32_t>(EnMsgType::ADD_GROUP_MSG),
                                  [this](const TcpConnectionPtr &conn, json &js, Timestamp &time)
                                  {
                                    addGroup(conn, js, time);
                                  }},
                                 {static_cast<int32_t>(EnMsgType::GROUP_CHAT_MSG),
                                  [this](const TcpConnectionPtr &conn, json &js, Timestamp &time)
                                  {
                                    groupChat(conn, js, time);
                                  }},
                                 {static_cast<int32_t>(EnMsgType::LOGOUT_MSG),
                                  [this](const TcpConnectionPtr &conn, json &js, Timestamp &time)
                                  {
                                    logout(conn, js, time);
                                  }},
                             }
{
  if (redis_.connect())
  {
    redis_.init_notify_handler(
        [this](int userid, std::string msg)
        {
          HandleRedisSubscribeMessage(userid, msg);
        });
  }
}

void ChatService::reset()
{
  // 把online状态的用户，设置成offline
  userModel_.ResetState();
}

void ChatService::login(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
  // 获取登录信息
  int id = js["id"].get<int>();
  std::string pwd = js["password"];

  // 查询
  User user = userModel_.query(id);

  json response;
  response["msgid"] = static_cast<int32_t>(EnMsgType::LOGIN_MSG_ACK);

  // 登录信息不匹配
  if (user.getId() != id || user.getPwd() != pwd)
  {
    response["errno"] = 1;
    response["errmsg"] = "username or password error";
    conn->send(response.dump());
    return;
  }

  // 已经登录
  if (user.getState() == "online")
  {
    response["errno"] = 2;
    response["errmsg"] = "this account has login, please use new account!";
    conn->send(response.dump());
    return;
  }

  // 登录成功
  // 向redis订阅channel(id)
  redis_.subscribe(id);

  // 组装用户基本消息
  response["errno"] = 0;
  response["id"] = user.getId();
  response["name"] = user.getName();

  {
    // 记录用户连接信息
    std::lock_guard<std::shared_mutex> lk(connMutex_);
    userConnMap_.insert({id, conn});
  }

  // 更新数据库用户状态
  user.SetState("online");
  userModel_.updateState(user);

  // 查询该用户是否有离线消息
  std::vector<std::string> offlineMsg;
  if (offlineMsgModel_.query(id, offlineMsg))
  {
    offlineMsgModel_.remove(id);
    response["offlinemsg"] = offlineMsg;
  }

  // 查询该用户好友信息并返回
  std::vector<User> userVec = friendModel_.query(id);
  if (!userVec.empty())
  {
    std::vector<std::string> userJsVec;
    for (auto &user : userVec)
    {
      json js;
      js["id"] = user.getId();
      js["name"] = user.getName();
      js["state"] = user.getState();
      userJsVec.emplace_back(js.dump());
    }
    response["friends"] = userJsVec;
  }

  // 查询该用户群组信息并返回
  std::vector<Group> groupVec = groupModel_.queryGroups(id);
  if (groupVec.size() > 0)
  {
    std::vector<std::string> allGroups;

    for (auto &group : groupVec)
    {
      json singleGroup;
      singleGroup["id"] = group.getId();
      singleGroup["groupname"] = group.getName();
      std::string temp = group.getDesc();
      singleGroup["groupdesc"] = group.getDesc();

      std::vector<std::string> groupUser;
      for (const auto &user : group.getGroupUser())
      {
        json js;
        js["id"] = user.getId();
        js["name"] = user.getName();
        js["state"] = user.getState();
        js["role"] = user.GetRole();
        groupUser.emplace_back(js.dump());
      }

      singleGroup["users"] = groupUser;
      allGroups.emplace_back(singleGroup.dump());
    }
    response["groups"] = allGroups;
  }

  conn->send(response.dump());
}

void ChatService::logout(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
  int32_t userid = js["id"].get<int32_t>();
  {
    std::lock_guard<std::shared_mutex> lk(connMutex_);
    auto it = userConnMap_.find(userid);
    if (it == userConnMap_.end())
      return;

    userConnMap_.erase(userid);
  }

  // 向redis中取消订阅redis
  redis_.unsubscribe(userid);

  // 标记用户下线
  userModel_.updateState(User(userid));
}

// 处理注册业务  name password
void ChatService::reg(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
  std::string name = js["name"];
  std::string pwd = js["password"];

  User user{-1, name, pwd};

  if (userModel_.insert(user))
  {
    // 注册成功
    json response;
    response["msgid"] = static_cast<int32_t>(EnMsgType::REG_MSG_ACK);
    response["errno"] = 0;
    response["id"] = user.getId();
    conn->send(response.dump());
  }
  else
  {
    // 注册失败
    json response;
    response["msgid"] = static_cast<int32_t>(EnMsgType::REG_MSG_ACK);
    response["errno"] = 1;
    conn->send(response.dump());
  }
}

MsgHandler
ChatService::getHandler(int msgId)
{
  // 记录错误日志， msgId没有对应的事件处理回调
  auto it = msgHandlerMap_.find(msgId);
  if (it == msgHandlerMap_.end())
  {
    return [msgId](const TcpConnectionPtr &, json &, Timestamp &)
    {
      // LOG_ERROR("msgId : %d has no msgHandler!", msgId);
    };
  }
  return msgHandlerMap_[msgId];
}

void ChatService::clientCloseException(const TcpConnectionPtr &conn)
{

  int32_t userid;
  {
    // 查找对应用户
    std::lock_guard<std::shared_mutex> lk(connMutex_);
    auto it = userConnMap_.begin();
    for (; it != userConnMap_.end(); it++)
    {
      if (it->second == conn)
        break;
    }

    if (it == userConnMap_.end())
    {
      // 没找到
      // LOG_INFO("user no found in database");
      return;
    }
    userid = it->first;

    // 从用户表删除用户连接信息
    userConnMap_.erase(it);
  }

  // 解除订阅
  redis_.unsubscribe(userid);

  // 更新用户状态信息
  userModel_.updateState(User(userid));
  // LOG_INFO("user exit exception, set state to offline");
}

void ChatService::oneChat(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
  int toid = js["toid"].get<int>();

  {
    std::shared_lock<std::shared_mutex> lk(connMutex_);
    auto it = userConnMap_.find(toid);

    if (it != userConnMap_.end())
    {
      // toid在线 且在本服务端
      it->second->send(js.dump());
      return;
    }
  }

  // toid在线，但不在本服务端
  User user = userModel_.query(toid);
  if (user.getState() == "online")
  {
    redis_.publish(toid, js.dump());
    return;
  }

  // toid不在线
  offlineMsgModel_.insert(toid, js.dump());
}

void ChatService::addFriend(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
  int32_t userid = js["id"].get<int>();
  int32_t friendid = js["friendid"].get<int>();

  friendModel_.insert(userid, friendid);
}

// 创建群组业务
void ChatService::createGroup(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
  int userid = js["id"].get<int>();
  std::string name = js["name"];
  std::string desc = js["groupdesc"];

  json response;
  response["msgid"] = static_cast<int32_t>(EnMsgType::CREATE_GROUP_ACK);

  Group group(-1, name, desc);
  if (!groupModel_.createGroup(group))
  {
    response["errno"] = 1;
    conn->send(response.dump());
    return;
  }
  groupModel_.addGroup(userid, group.getId(), "creator");
  response["errno"] = 0;
  response["groupid"] = group.getId();
  conn->send(response.dump());
}

void ChatService::addGroup(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
  int userid = js["id"].get<int32_t>();
  int groupid = js["groupid"].get<int32_t>();
  groupModel_.addGroup(userid, groupid, "normal");
}

void ChatService::groupChat(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
  int userid = js["id"].get<int>();
  int groupid = js["groupid"].get<int>();
  std::vector<int> useridVec = groupModel_.queryGroupUsers(userid, groupid);

  std::shared_lock<std::shared_mutex> lk(connMutex_);
  for (auto &userid : useridVec)
  {
    auto it = userConnMap_.find(userid);

    // userid在线且在本服务端，直接发送
    if (it != userConnMap_.end())
    {
      it->second->send(js.dump());
      continue;
    }

    // userid在线，但不在本服务端，从发布到redis对应通道上
    User user = userModel_.query(userid);
    if (user.getState() == "online")
    {
      redis_.publish(userid, js.dump());
      continue;
    }

    // userid不在线
    offlineMsgModel_.insert(userid, js.dump());
  }
}

void ChatService::HandleRedisSubscribeMessage(int userid, const std::string &msg)
{
  std::lock_guard<std::shared_mutex> lk(connMutex_);

  auto it = userConnMap_.find(userid);
  if (it != userConnMap_.end())
  {
    it->second->send(msg);
    return;
  }

  offlineMsgModel_.insert(userid, msg);
}