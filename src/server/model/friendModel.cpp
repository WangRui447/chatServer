#include "friendModel.hpp"
#include "db.h"

// 添加好友关系
bool FriendModel::insert(int userid, int friendid)
{
  char sql[1024] = {0};
  std::snprintf(sql, sizeof(sql), "insert into friend values(%d, %d)", userid, friendid);

  MySQL mysql;

  if (!mysql.connect() || !mysql.update(sql))
  {
    return false;
  }

  return true;
}

// 返回用户好友列表
std::vector<User> FriendModel::query(int userid)
{
  char sql[1024] = {0};
  std::snprintf(sql, sizeof(sql), "select a.id, a.name, a.state from user a inner join friend b on b.friendid = a.id where b.userid=%d", userid);

  MySQL mysql;
  std::vector<User> friendVec;

  // 连接失败
  if (!mysql.connect())
  {
    return friendVec;
  }

  // 查询
  // MYSQL_RES *res = mysql.query(sql);
  ResPtr res(mysql.query(sql), mysql_free_result);
  if (res == nullptr) // 失败
  {
    return friendVec;
  }

  MYSQL_ROW row{nullptr};
  while ((row = mysql_fetch_row(res.get())) != nullptr)
  {
    User user;
    user.setId(atoi(row[0]));
    user.setName(row[1]);
    user.SetState(row[2]);
    friendVec.emplace_back(user);
  }

  return friendVec;
}