#include "UserModel.hpp"
#include "db.h"
bool UserModel::insert(User& user)
{
  // 组装Sql语句
  char sql[1024] = {0};
  std::snprintf(sql, sizeof(sql), "insert into user(name, password, state) values('%s','%s','%s')",
        user.getName().c_str(), user.getPwd().c_str(), user.getState().c_str());
  
  MySQL mysql;
  
  if(!mysql.connect() || !mysql.update(sql))
  {
    return false;
  }

  // 获取插入成功的用户数据生成的主键id
  user.setId(mysql_insert_id(mysql.GetConnection()));
  
  return true;
}

    // 根据用户号码查询用户信息
User UserModel::query(int id)
{
  char sql[1024] = {0};
  std::snprintf(sql, sizeof(sql), "select * from user where id = %d", id);
  
  MySQL mysql;
  User user;

  //连接失败
  if(!mysql.connect())
  {
    return user;
  }
  
  //查询
  // MYSQL_RES *res = mysql.query(sql);
  ResPtr res(mysql.query(sql), mysql_free_result);
  if(res == nullptr)  //失败
  {
    return user;
  }
  
  //拿出一行
  MYSQL_ROW row = mysql_fetch_row(res.get());
  if(row == nullptr)
  {
    return user;
  }
  
  
  user.setId(atoi(row[0]));
  user.setName(row[1]);
  user.SetPwd(row[2]);
  user.SetState(row[3]);
  

  return user;
}

// 更新用户的状态信息
bool UserModel::updateState(const User& user)
{
  char sql[1024] = {0};
  std::snprintf(sql, sizeof(sql),"update user set state = '%s' where id = %d", user.getState().data(), user.getId());

  MySQL mysql;
  
  if(!mysql.connect() || !mysql.update(sql))
  {
    return false;
  }

  return true;
}

    // 重置用户的状态信息
void UserModel::ResetState()
{
  char sql[1024] = {0};
  std::snprintf(sql, sizeof(sql),"update user set state = 'offline' where state = 'online'");

  MySQL mysql;
  
  if(mysql.connect())
  {
    mysql.update(sql);
  }
}