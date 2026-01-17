#include "groupModel.hpp"
#include "db.h"
#include <mymuduo/Logger.h>
// 创建群组
bool GroupModel::createGroup(Group &group)
{
  char sql[1024] = {0};
  snprintf(sql, sizeof(sql), "insert into AllGroup(groupname,groupdesc) values('%s','%s')", group.getName().c_str(), group.getDesc().c_str());

  MySQL mysql;

  if (!mysql.connect() || !mysql.update(sql))
  {
    return false;
  }

  group.setId(mysql_insert_id(mysql.GetConnection()));
  return true;
}

// 加入群组
void GroupModel::addGroup(int userid, int groupid, const std::string &role)
{
  char sql[1024] = {0};
  snprintf(sql, sizeof(sql), "insert into GroupUser(groupid,userid,grouprole) values(%d,%d,'%s')", groupid, userid,  role.c_str());

  MySQL mysql;

  if (!mysql.connect() || !mysql.update(sql))
  {
    LOG_ERROR("connect to or update database faild");
  }
}

// 查询用户所在群组信息
std::vector<Group>
GroupModel::queryGroups(int userid)
{
  char sql[1024] = {0};
  snprintf(sql, sizeof(sql), "SELECT AllGroup.id,AllGroup.groupname,AllGroup.groupdesc FROM AllGroup INNER JOIN GroupUser ON GroupUser.groupid=AllGroup.id WHERE GroupUser.userid=%d", userid);

  MySQL mysql;
  std::vector<Group> groupVec;

  // 连接失败
  if (!mysql.connect())
  {
    return groupVec;
  }

  // 查询失败
  // MYSQL_RES *res = mysql.query(sql);
  ResPtr res(mysql.query(sql), mysql_free_result);
  if (res == nullptr)
  {
    return groupVec;
  }

  // 查询组信息
  MYSQL_ROW row;
  while ((row = mysql_fetch_row(res.get())) != nullptr)
  {
    Group group;
    group.setId(atoi(row[0]));
    group.setName(row[1]);
    group.setDesc(row[2]);
    groupVec.emplace_back(std::move(group));
  }

  // 查询群组成员信息
  for (auto &group : groupVec)
  {
    snprintf(sql, sizeof(sql), "SELECT user.id,user.name,user.state,b.grouprole FROM user INNER JOIN GroupUser ON GroupUser.userid=user.id where GroupUser.groupid=%d", group.getId());

    MYSQL_RES *res = mysql.query(sql);
    if (res == nullptr)
      continue;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != nullptr)
    {
      GroupUser user;
      user.setId(atoi(row[0]));
      user.setName(row[1]);
      user.SetState(row[2]);
      user.SetRole(row[3]);
      group.addGroupUser(std::move(user));
    }
    mysql_free_result(res);
  }
  return groupVec;
}

// 根据指定的groupid查询群组用户id列表，除userid自己，主要用户群聊业务给群组其它成员群发消息
std::vector<int>
GroupModel::queryGroupUsers(int userid, int groupid)
{
  char sql[1024] = {0};
  snprintf(sql, sizeof(sql), "SELECT userid from GroupUser where groupid = %d and userid != %d", groupid, userid);

  std::vector<int> idVec;

  MySQL mysql;
  if (!mysql.connect())
  {
    return idVec;
  }
  
  // MYSQL_RES* res = mysql.query(sql);
  ResPtr res(mysql.query(sql), mysql_free_result);
  if(res == nullptr)
  {
    return idVec;
  }

  MYSQL_ROW row;
  while((row = mysql_fetch_row(res.get())) != nullptr)
  {
    idVec.push_back(atoi(row[0]));
  }
  return idVec;
}