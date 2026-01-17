#include "OfflineMsgModel.hpp"
#include "db.h"
// 存储用户的离线消息
void OfflineMsgModel::insert(int userid, std::string msg)
{
  char sql[1024] = {0};
  std::snprintf(sql, sizeof(sql), "insert into offlineMessage(userid,message) value(%d, '%s')", userid, msg.c_str());

  MySQL mysql;
  if (!mysql.connect() || !mysql.update(sql))
  {
    return;
  }
}

// 删除用户的离线消息
void OfflineMsgModel::remove(int userid)
{
  char sql[1024] = {0};
  std::snprintf(sql, sizeof(sql), "delete from offlineMessage where userid=%d", userid);

  MySQL mysql;
  if (!mysql.connect() || !mysql.update(sql))
  {
    return;
  }
}

// 查询用户的离线消息
int
OfflineMsgModel::query(int userid, std::vector<std::string> &msgVec)
{
  char sql[1024] = {0};
  std::snprintf(sql, sizeof(sql), "select MESSAGE from offlineMessage where userid=%d", userid);
  int count{-1};
  MySQL mysql;

  //连接失败
  if(!mysql.connect())
  {
    return -1;
  }
  
  //查询
  // MYSQL_RES *res = mysql.query(sql);
  ResPtr res(mysql.query(sql), mysql_free_result);
  if(res == nullptr)  //失败
  {
    return -1;
  }
  count++;

  //拿出一行
  MYSQL_ROW row{nullptr};
  while((row = mysql_fetch_row(res.get())) != nullptr)
  {
    count++;
    msgVec.emplace_back(row[0]);
  }
  
  return count;
}