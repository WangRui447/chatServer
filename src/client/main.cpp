#include "json.hpp"
#include <iostream>
#include <sys/types.h> /* See NOTES */
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <thread>
#include <unordered_map>
#include <sstream>
#include <string>
#include <atomic>
#include <semaphore.h>
#include "public.hpp"
#include "user.hpp"
#include "group.hpp"
using std::cerr;
using std::cin;
using std::cout;
using std::endl;
using json = nlohmann::json;

User g_currentUser;
std::vector<User> g_currentUserFriendList;
std::vector<Group> g_currentUserGroupList;

bool isMainMenuRunning{false};
// 用于读写线程之间的通信
sem_t rwsem;
std::atomic_bool g_loginSuccess{false};

void showCurrentUserDate();
void readTaskHandler(int32_t clientfd);
void mainMenu(int32_t clientfd);

int main(int argc, char **argv)
{
  if (argc < 3)
  {
    std::cerr << "command invalid! example: ./ChatClinet 127.0.0.1 8000" << std::endl;
    exit(-1);
  }

  char *ip = argv[1];
  uint16_t port = atoi(argv[2]);

  // 创建clinet端的socket
  int clientfd = socket(AF_INET, SOCK_STREAM, 0);
  if (clientfd < 0)
  {
    std::cerr << "socket create faild!" << std::endl;
    exit(-1);
  }

  // 填写client需要连接的server信息ip+port
  sockaddr_in server;
  memset(&server, 0, sizeof(server));
  server.sin_family = AF_INET;
  server.sin_port = htons(port);
  server.sin_addr.s_addr = inet_addr(ip);

  // clinet和server进行连接
  if (connect(clientfd, (sockaddr *)&server, sizeof(sockaddr_in)) < 0)
  {
    std::cerr << "connect faild!" << std::endl;
    close(clientfd);
    exit(-1);
  }

  sem_init(&rwsem, 0, 0);
  // 连接服务器成功，启动子线程用来专门接收
  std::thread readTask(readTaskHandler, clientfd);
  readTask.detach();

  enum class Choice
  {
    LOGIN = 1,
    REGISTER,
    QUIT
  };
  for (;;)
  {
    // 显示首页面菜单 登录、注册、退出
    cout << "========================" << endl;
    cout << "1. login" << endl;
    cout << "2. register" << endl;
    cout << "3. quit" << endl;
    cout << "========================" << endl;
    cout << "choice:";

    std::string input;
    std::cin >> input;
    int select = 0;

    try
    {
      select = std::stoi(input);
    }
    catch (const std::exception &e)
    {
      select = 0;
    }

    Choice choice = static_cast<Choice>(select);
    switch (choice)
    {
    case Choice::LOGIN: // login 业务
    {
      cout << "========login===========" << endl;
      int id = 0;
      std::string password;

      cout << "userid:";
      cin >> id;
      cout << "password: ";
      cin >> password;
      cin.ignore(1024, '\n');

      json js;
      js["msgId"] = static_cast<int32_t>(EnMsgType::LOGIN_MSG);
      js["id"] = id;
      js["password"] = password;
      std::string request = js.dump();

      g_loginSuccess.store(false);
      // 发送
      int32_t len = send(clientfd, request.c_str(), request.size(), 0);
      if (len < 0)
      {
        cerr << "send login faild!" << endl;
        continue;
      }
      sem_wait(&rwsem);
      if (g_loginSuccess.load())
      {
        isMainMenuRunning = true;
        mainMenu(clientfd);
      }
    }
    break;

    case Choice::REGISTER: // register业务
    {
      cout << "=======register==========" << endl;
      std::string name;
      std::string password;

      cout << "username: ";
      std::cin.ignore(1024, '\n');
      std::getline(std::cin, name);
      cout << "password: ";
      cin >> password;

      json js;
      js["msgId"] = static_cast<int32_t>(EnMsgType::REG_MSG);
      js["name"] = name.c_str();
      js["password"] = password.c_str();
      std::string request = js.dump();
      std::printf("%s\n", request.c_str());

      // send
      int32_t len = send(clientfd, request.c_str(), request.size(), 0);
      if (len < 0)
      {
        std::cerr << "send faild!" << std::endl;
        continue;
      }
      sem_wait(&rwsem);
    }
    break;

    case Choice::QUIT: // quit业务
    {
      close(clientfd);
      sem_destroy(&rwsem);
      cout << "quit" << endl;
      exit(0);
    }
    break;

    default:
    {
      cout << "invalid choice!" << endl;
    }
    break;
    }
  }

  return 0;
}

// 处理登录的响应逻辑
void doLoginResponse(const json &response)
{
  // 登录失败
  if (0 != response["errno"].get<int>())
  {
    cerr << response["errmsg"] << endl;
    return;
  }

  // 登录成功
  g_loginSuccess.store(true);
  g_currentUser.setId(response["id"].get<int>());
  g_currentUser.setName(response["name"]);

  // 记录当前用户好友列表信息
  if (response.contains("friends"))
  {
    std::vector<std::string> friends = response["friends"];
    for (auto &f : friends)
    {
      json friendJs = json::parse(f);
      User user;
      user.setId(friendJs["id"].get<int>());
      user.setName(friendJs["name"]);
      user.SetState(friendJs["state"]);
      g_currentUserFriendList.emplace_back(std::move(user));
    }
  }

  // 记录当前用户群组列表信息
  if (response.contains("groups"))
  {
    std::vector<std::string> groups = response["groups"];
    for (auto &g : groups)
    {
      json groupJs = json::parse(g);
      Group group;
      group.setId(groupJs["id"].get<int>());
      group.setName(groupJs["groupname"]);
      group.setDesc(groupJs["groupdesc"]);

      std::vector<std::string> groupUsers = groupJs["users"];
      for (auto &groupUser : groupUsers)
      {
        json gpUserJs = json::parse(groupUser);
        GroupUser gpUser;

        gpUser.setId(gpUserJs["id"].get<int>());
        gpUser.setName(gpUserJs["name"]);
        gpUser.SetState(gpUserJs["state"]);
        gpUser.SetRole(gpUserJs["role"]);
        group.addGroupUser(std::move(gpUser));
      }
      g_currentUserGroupList.emplace_back(std::move(group));
    }
  }

  // 显示当前登录用户的基本信息
  showCurrentUserDate();

  // 显示当前用户的离线信息 个人聊天信息或群组消息
  if (response.contains("offlinemsg"))
  {
    std::vector<std::string> msgVec = response["offlinemsg"];
    for (auto &msg : msgVec)
    {
      json js = json::parse(msg);
      if (js["msgId"].get<int32_t>() == static_cast<int32_t>(EnMsgType::GROUP_CHAT_MSG))
      {
        // group chat
        cout << js["groupname"] << ": [" << js["id"] << "] " << js["name"] << " said:" << js["msg"] << endl;
      }
      else if (js["msgId"].get<int32_t>() == static_cast<int32_t>(EnMsgType::ONE_CHAT_MSG))
      {
        // one chat
        // time+[id]+name+said:+xxxx
        cout << "[" << js["id"] << "] " << js["name"] << " said:" << js["msg"] << endl;
      }
    }
  }
}

void doRegResponse(const json &response)
{
  if (0 != response["errno"].get<int>()) // 注册失败
  {
    std::cerr << " is already exist, register error!" << endl;
  }
  else
  {
    cout << " register sucess, userid is " << response["id"]
         << ", do not forget it!" << endl;
  }
}

void readTaskHandler(int32_t clientfd)
{
  for (;;)
  {
    char buffer[1024] = {};
    if (recv(clientfd, buffer, sizeof(buffer), 0) <= 0)
    {
      close(clientfd);
      exit(-1);
    }

    // 接收chatServer转发的数据，反序列化成json数据对象
    json js = json::parse(buffer);
    EnMsgType msgId = static_cast<EnMsgType>(js["msgid"].get<int32_t>());

    switch (msgId)
    {
    case EnMsgType::LOGIN_MSG_ACK:
    {
      doLoginResponse(js);
      sem_post(&rwsem); // 通知主线程处理完成
    }
    break;
    case EnMsgType::REG_MSG_ACK:
    {
      doRegResponse(js);
      sem_post(&rwsem); // 通知主线程处理完成
    }
    break;
    case EnMsgType::ONE_CHAT_MSG:
    {
      cout << "[" << js["id"] << "] " << js["name"] << " said: " << js["msg"] << endl;
    }
    break;

    case EnMsgType::GROUP_CHAT_MSG:
    {
      cout << js["groupname"] << " : [" << js["id"] << "] " << js["name"] << " said: " << js["msg"] << endl;
    }
    break;

    default:
      cerr << "revc message wrong" << endl;
      break;
    }
  }
}

void showCurrentUserDate()
{
  cout << "==========================" << endl;
  cout << "current login user id:" << g_currentUser.getId() << " name:" << g_currentUser.getName() << endl;
  cout << "==========================" << endl;

  if (!g_currentUserFriendList.empty())
  {
    cout << "======friend list=======" << endl;
    for (auto &u : g_currentUserFriendList)
    {
      cout << u.getId() << " " << u.getName() << endl;
    }
  }

  if (!g_currentUserGroupList.empty())
  {
    cout << "======group list=======" << endl;
    for (auto &g : g_currentUserGroupList)
    {
      cout << g.getId() << "\ngroup name:\n " << g.getName() << "\ngroup describe:\n"
           << g.getDesc() << endl;
      for (auto &u : g.getGroupUser())
      {
        cout << u.getId() << " " << u.getName() << " " << u.GetRole() << endl;
      }
    }
  }
  cout << "==========================" << endl;
}

// "help" command handler
void help(int fd = 0, std::string str = "");
// "chat" command handler
void chat(int, std::string);
// "addfriend" command handler
void addfriend(int, std::string);
// "creategroup" command handler
void creategroup(int, std::string);
// "addgroup" command handler
void addgroup(int, std::string);
// "groupchat" command handler
void groupchat(int, std::string);
// "loginout" command handler
void loginout(int, std::string);

std::unordered_map<std::string, std::string> commandMap = {
    {"help", "显示所有支持的命令，格式help"},
    {"chat", "一对一聊天，格式chat:friendid:message"},
    {"addfriend", "添加好友，格式addfriend:friendid"},
    {"creategroup", "创建群组，格式creategroup:groupname:groupdesc"},
    {"addgroup", "加入群组，格式addgroup:groupid"},
    {"groupchat", "群聊，格式groupchat:groupid:message"},
    {"loginout", "注销，格式loginout"}};

// 注册系统支持的客户端命令处理
std::unordered_map<std::string, std::function<void(int, std::string)>> commandHandlerMap = {
    {"help", help},
    {"chat", chat},
    {"addfriend", addfriend},
    {"creategroup", creategroup},
    {"addgroup", addgroup},
    {"groupchat", groupchat},
    {"loginout", loginout}};

void mainMenu(int32_t clientfd)
{
  help();

  std::string commandBuf;
  for (; isMainMenuRunning;)
  {
    std::getline(std::cin, commandBuf);
    std::string command;
    size_t idx = 0;
    if ((idx = commandBuf.find(":")) == std::string::npos)
    {
      command = commandBuf;
    }
    else
    {
      command = commandBuf.substr(0, idx);
    }

    auto it = commandHandlerMap.find(command);
    if (it == commandHandlerMap.end())
    {
      cerr << "invalid input command!" << endl;
      continue;
    }
    // 调用响应的命令时间处理回调
    std::string args = (idx == std::string::npos) ? "" : commandBuf.substr(idx + 1);
    it->second(clientfd, args);
  }
}

// 处理"help"命令
void help(int, std::string)
{
  cout << "show command list >>> " << endl;

  for (auto &p : commandMap)
    cout << p.first << " : " << p.second << endl;
  cout << endl;
}

void chat(int clientfd, std::string str)
{
  std::istringstream iss(str);
  std::string friendId;
  std::string message;

  std::getline(iss, friendId, ':');
  std::getline(iss, message);

  json js;
  js["msgId"] = static_cast<int32_t>(EnMsgType::ONE_CHAT_MSG);
  js["id"] = g_currentUser.getId();
  js["toid"] = std::stoi(friendId);
  js["name"] = g_currentUser.getName();
  js["msg"] = message.c_str();

  std::string buffer = js.dump();

  if (send(clientfd, buffer.c_str(), buffer.size(), 0) < 0)
  {
    cerr << "send buffer faild: " << buffer << endl;
  }
}

void addfriend(int clientfd, std::string str)
{
  json js;
  js["msgId"] = static_cast<int32_t>(EnMsgType::ADD_FRIEND_MSG);
  js["id"] = g_currentUser.getId();
  js["friendid"] = atoi(str.c_str());

  std::string buffer = js.dump();
  if (send(clientfd, buffer.c_str(), buffer.size(), 0) < 0)
  {
    cerr << "add friend msg error" << endl;
  }
}

void creategroup(int clientfd, std::string str)
{
  std::string groupname, groupdesc;
  std::istringstream iss(std::move(str));

  std::getline(iss, groupname, ':');
  std::getline(iss, groupdesc);

  json js;
  js["msgId"] = static_cast<int32_t>(EnMsgType::CREATE_GROUP_MSG);
  js["id"] = g_currentUser.getId();
  js["name"] = groupname;
  js["groupdesc"] = groupdesc;

  std::string buffer = js.dump();
  if (send(clientfd, buffer.c_str(), buffer.size(), 0) < 0)
  {
    cerr << "create group faild!" << endl;
    return;
  }

  int len;
  char recvBuffer[1024] = {0};
  len = recv(clientfd, recvBuffer, sizeof(recvBuffer) - 1, 0);
  if (len < 0) // 接收失败
  {
    cerr << "create group receive message faild" << endl;
    return;
  }
  recvBuffer[len] = '\0';
  json jsBuffer = json::parse(recvBuffer);
  if (jsBuffer["errno"].get<int32_t>() != 0) // 创建失败
  {
    cerr << "create group faild" << endl;
    return;
  }

  cout << "create group sucess! group id: " << jsBuffer["groupid"] << endl;
}

void addgroup(int clientfd, std::string str)
{
  int32_t groupid = std::stoi(str);
  json js;
  js["msgId"] = static_cast<int32_t>(EnMsgType::ADD_GROUP_MSG);
  js["id"] = g_currentUser.getId();
  js["groupid"] = groupid;
  std::string buffer = js.dump();
  std::cout << buffer << endl;
  if (send(clientfd, buffer.c_str(), buffer.size(), 0) < 0)
  {
    cerr << "addgroup faild" << endl;
    return;
  }
  Group group;
}

void groupchat(int clientfd, std::string str)
{
  size_t idx = str.find(":");
  int32_t groupid = std::stoi(str.substr(0, idx));
  std::string message = str.substr(idx + 1);
  auto it = std::find_if(g_currentUserGroupList.begin(), g_currentUserGroupList.end(),
                         [groupid](Group &g)
                         {
                           return g.getId() == groupid;
                         });
  if (it == g_currentUserGroupList.end())
  {
    cerr << "group " << groupid << " not found!" << endl;
    return;
  }

  // 构建并发送消息
  json js;
  js["msgId"] = static_cast<int32_t>(EnMsgType::GROUP_CHAT_MSG);
  js["id"] = g_currentUser.getId();
  js["name"] = g_currentUser.getName();
  js["groupid"] = groupid;
  js["groupname"] = (*it).getName();
  js["msg"] = message;

  std::string buffer = js.dump();
  if (send(clientfd, buffer.c_str(), buffer.size(), 0) < 0)
  {
    cerr << "send group chat msg error" << endl;
  }
}

void loginout(int clientfd, std::string str)
{
  json js;
  js["id"] = g_currentUser.getId();
  js["msgId"] = EnMsgType::LOGOUT_MSG;
  std::string buffer{js.dump()};
  if (send(clientfd, buffer.c_str(), buffer.size(), 0) < 0)
  {
    cerr << "send logout message faild" << endl;
    return;
  }
  isMainMenuRunning = false;
}