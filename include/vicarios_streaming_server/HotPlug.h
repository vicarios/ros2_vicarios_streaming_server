#pragma once

#include <libudev.h>
#include <thread>
#include <functional>
#include <vector>
#include <string>

using namespace std;

using cb_newcamera = std::function<void(string, string, string)>;

class HotPlugRunner
{
public:

  HotPlugRunner();
  ~HotPlugRunner();

  void Start();
  bool Shutdown();

  void BindOnCameraConnect(cb_newcamera function_to_bind);
  void BindOnCameraDisconnect(cb_newcamera function_to_bind);
  void EnumerateDevices();

private:

  std::thread* Thread = nullptr;

  void Run();
  bool StopThreadInternal();

  void PrintDeviceInfo(struct udev_device *dev, string action = "enumerating");


  void OnCameraConnected(string camera_name, string camera_path, string vendor_id);
  void OnCameraDisconnected(string camera_name, string camera_path, string vendor_id);



  bool bShouldRun;

  std::vector<cb_newcamera> on_connect_callbacks;

  std::vector<cb_newcamera> on_disconnect_callbacks;

  inline static int unnamed_cameras_num = 0;
};
