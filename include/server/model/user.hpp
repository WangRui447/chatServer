#pragma once
#include <string>

class User
{
public:
  explicit User(int id = -1, const std::string &name = "", const std::string &password = "", const std::string &state = "offline") : 
            id_(id), 
            name_{name}, 
            password_(password), 
            state_(state)
  {
  }
  void setId(const int id) { id_ = id; }
  void setName(std::string name) { name_ = std::move(name); }
  void SetPwd(std::string pwd) { password_ = std::move(pwd); }
  void SetState(std::string state) { state_ = std::move(state); }

  int getId() const noexcept { return id_; }
  std::string getName() const noexcept { return name_; }
  std::string getPwd() const noexcept { return password_; }
  std::string getState() const noexcept { return state_; }

protected:
  int id_;
  std::string name_;
  std::string password_;
  std::string state_;
};