#include "vicarios_streaming_server/HotPlug.h"


#include <iostream>
#include <sstream>
#include <unistd.h>
#include <chrono>
#include <sys/types.h>
#include <dirent.h>
#include <cstdlib>
#include <fcntl.h>


HotPlugRunner::HotPlugRunner()
{
    bShouldRun = false;
    Thread = nullptr;//new std::thread(&HotPlugRunner::Run, this);
}

void HotPlugRunner::Start()
{
    if(!Thread)
    {
        bShouldRun = true;
        Thread = new std::thread(&HotPlugRunner::Run, this);
    }
    else
    {
        cout<<"HotPlugRunner thread is already running."<<endl;
    }
}


HotPlugRunner::~HotPlugRunner()
{
   Shutdown();

   if(Thread)
   {
        delete Thread;
        Thread = nullptr;
   }
}

void HotPlugRunner::Run()
{
    //thread loop
    //set this  to true for blocking behavior of udev_monitor_receive_device(...) function
    bool bShouldBlock = false;

    struct udev_device *dev;

    struct udev *udev = udev_new();
    if (!udev)
    {
        cout << "Can't create udev" <<endl;
    }

    struct udev_monitor *mon = udev_monitor_new_from_netlink(udev, "udev");
    udev_monitor_filter_add_match_subsystem_devtype(mon, "video4linux", NULL);
    udev_monitor_enable_receiving(mon);

    int fd = udev_monitor_get_fd(mon);

    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1)
    {
        cout<<"HotPlugDetect: cannot get flags for fd with udev_monitor_get_fd(...)"<<endl;
    }

    if(bShouldBlock)
      flags &= ~O_NONBLOCK;

    fcntl(fd, F_SETFL, flags);
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(fd, &fds);

    cout << "waiting for device-related events" << endl << endl;

    while(bShouldRun)
    {
        dev = udev_monitor_receive_device(mon);

        if (dev && udev_device_get_devnode(dev) != nullptr)
        {
            // check what just happened and print some info about it
            string action = (std::string)udev_device_get_action(dev);

            cout << endl;

            if( action == "add" )
            {
                cout << "NEW DEVICE CONNECTED:" << endl;
            }
            else if (action == "remove")
            {
                cout << "DEVICE REMOVAL: " << endl;
                cout<<"Removing device: "<< udev_device_get_sysname(dev)<<endl;
            }
            else if (action == "bind")
            {
                cout << "DEVICE BINDING: " << endl;
                cout<<"Binding device: "<< udev_device_get_sysname(dev)<<endl;
            }

            else if (action == "unbind")
            {
                cout << "DEVICE UNBINDING: " << endl;
                cout<<"Unbinding device: "<< udev_device_get_sysname(dev)<<endl;
            }
            else // some other action
            {
                cout << "Action: " << action <<endl;
            }

            PrintDeviceInfo(dev, action);

            // unref the device
            udev_device_unref(dev);
        }

		usleep(100*1000);
    }

    udev_monitor_unref(mon);
}

bool HotPlugRunner::Shutdown()
{
    std::cout<<"HotPlugRunner::Shutdown called."<<std::endl;
    // stops the thread
    if(StopThreadInternal())
    {
        if (Thread)
        {
            if(Thread->joinable())
            {
                Thread->detach();

                delete Thread;
                Thread = nullptr;

                return true;
            }
        }
    }

    return false;
}

bool HotPlugRunner::StopThreadInternal()
{
    bShouldRun = false;

    return true;
}

void HotPlugRunner::OnCameraConnected(string camera_name, string camera_path, string vendor_id)
{
    for(auto cb : on_connect_callbacks)
    {
        cb(camera_name, camera_path, vendor_id);
    }
}

void HotPlugRunner::OnCameraDisconnected(string camera_name, string camera_path, string vendor_id)
{
    for(auto cb : on_disconnect_callbacks)
    {
        cb(camera_name, camera_path, vendor_id);
    }
}


 void HotPlugRunner::BindOnCameraConnect(cb_newcamera function_to_bind)
 {
     on_connect_callbacks.push_back(function_to_bind);
 }

 void HotPlugRunner::BindOnCameraDisconnect(cb_newcamera function_to_bind)
 {
     on_disconnect_callbacks.push_back(function_to_bind);
 }

 void HotPlugRunner::PrintDeviceInfo(struct udev_device *dev, string action)
 {
     string path;
     path = udev_device_get_devnode(dev);

     dev = udev_device_get_parent_with_subsystem_devtype(dev,"usb","usb_device");

     if (!dev)
     {
         printf("Unable to find parent usb device.");
         return;
     }

     printf("Device Node Path: %s\n", path.c_str());

     printf("  VID/PID: %s %s\n",
         udev_device_get_sysattr_value(dev, "idVendor"),
         udev_device_get_sysattr_value(dev, "idProduct"));

     printf("  Manufacturer: %s\n  Product: %s\n",
         udev_device_get_sysattr_value(dev, "manufacturer"),
         udev_device_get_sysattr_value(dev, "product"));


     printf("  Model from database: %s\n", udev_device_get_property_value(dev, "ID_MODEL_FROM_DATABASE"));
     printf("  Vendor from database: %s\n", udev_device_get_property_value(dev, "ID_VENDOR_FROM_DATABASE"));

     string model;
     if(udev_device_get_property_value(dev, "ID_MODEL_FROM_DATABASE"))
        model = udev_device_get_property_value(dev, "ID_MODEL_FROM_DATABASE");

    if(model == "")
    {
        model = udev_device_get_sysattr_value(dev, "product");
    }

    if(model == "")
    {
        model = "no_name_" + HotPlugRunner::unnamed_cameras_num;
        HotPlugRunner::unnamed_cameras_num++;
    }


    string vendor_id;
    if(udev_device_get_sysattr_value(dev, "idVendor"))
       vendor_id = udev_device_get_sysattr_value(dev, "idVendor");

     printf("  Serial: %s\n", udev_device_get_sysattr_value(dev, "serial"));

     printf("\n");

     if(action == "add" || action == "enumerating")
        OnCameraConnected(model, path, vendor_id);
     else if(action == "remove")
        OnCameraDisconnected(model, path, vendor_id);
 }


 void HotPlugRunner::EnumerateDevices()
 {
     struct udev *udev = udev_new();
     if (!udev)
     {
         cout << "Can't create udev" <<endl;
     }

     int devices_num = 0;

     struct udev_enumerate *enumerate = udev_enumerate_new(udev);
     // maybe we could try something a bit more specific instead of "usb", like "video4linux" ?
     udev_enumerate_add_match_subsystem(enumerate, "video4linux");
     udev_enumerate_scan_devices(enumerate);
     struct udev_list_entry *dev_list_entry, *devices = udev_enumerate_get_list_entry(enumerate);
     struct udev_device *dev;

     cout << endl << "ENUMERATING CURRENTLY CONNECTED USB DEVICES:" <<endl<<endl;

     udev_list_entry_foreach(dev_list_entry, devices)
     {
         const char *path;
         path = udev_list_entry_get_name(dev_list_entry);
         dev = udev_device_new_from_syspath(udev, path);

         if( udev_device_get_devnode(dev) != nullptr )
         {
             PrintDeviceInfo(dev);
             devices_num++;
         }
         udev_device_unref(dev);
     }
     udev_enumerate_unref(enumerate);

     cout << endl << "Number of available devices: " << devices_num << endl<<endl;

     return;
 }
