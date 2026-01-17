#pragma once
#include "json.hpp"
enum class EnMsgType
{
  LOGIN_MSG = 1,  //登录消息
  LOGOUT_MSG,  //注销消息
  REG_MSG,  //注册消息
  LOGIN_MSG_ACK,  //登录响应消息
  REG_MSG_ACK,  //注册响应消息
  ONE_CHAT_MSG, //聊天消息
  ADD_FRIEND_MSG, //添加好友消息
  CREATE_GROUP_MSG,   // 创建群组
  CREATE_GROUP_ACK,   //创建群组响应消息
  ADD_GROUP_MSG,      // 加入群组
  GROUP_CHAT_MSG,     // 群聊天
};
