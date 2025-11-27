# Vicarios Streaming Server

This is a new repository based on the old one which can be found at https://gitlab.iit.it/vicarios/vicario_streaming_server .
The reason why a second repository has been made, is that this is the start of a refactoring of the original one.
This README file will be updated accordingly.

Here's a draft scheme of the new structure of the server:

<img src="img/refactoring_draft.png" alt="draft_refactoring" width="600"/>
<br>
<br>
<br>

## Setting up the Jetson

### Requirements

- The vicarios_messaging ros package is required: https://gitlab.iit.it/vicarios/vicarios_messaging

_If error check if vicarios_messaging is installed in the same ROS workspace._

### 0 - Make your life easier

The following .bashrc file contains some interesting aliases and settings to help moving around with the Jetson. It is strongly suggested to have something like this to help throughout the development, or even better while running a demo.

https://gitlab.iit.it/vicarios/jetson-utilities/-/blob/master/bash-scripts/.bashrc

### 1 - Microphone
The microphone acquisition + streaming relies on the trx library, version 0.3 (http://www.pogo.org.uk/~mark/trx/). The server code launches the tx command, you can check the `mic.c` file to see where that happens.
In order for trx to properly work, the following lines need to be added to the Jetson `limits.conf` file. These changes need to be applied with root privileges.
The `rtrprio` item is the maximum allowed real time priority for the specified user, in our case `vicarios`.

```conf
vicarios	soft	rtprio		-1
vicarios	hard	rtprio		-1
```

Here's an example of the file currently on a working Jetson setup:


```conf
# /etc/security/limits.conf
#
#Each line describes a limit for a user in the form:
#
#<domain>        <type>  <item>  <value>
#
#Where:
#<domain> can be:
#        - a user name
#        - a group name, with @group syntax
#        - the wildcard *, for default entry
#        - the wildcard %, can be also used with %group syntax,
#                 for maxlogin limit
#        - NOTE: group and wildcard limits are not applied to root.
#          To apply a limit to the root user, <domain> must be
#          the literal username root.
#
#<type> can have the two values:
#        - "soft" for enforcing the soft limits
#        - "hard" for enforcing hard limits
#
#<item> can be one of the following:
#        - core - limits the core file size (KB)
#        - data - max data size (KB)
#        - fsize - maximum filesize (KB)
#        - memlock - max locked-in-memory address space (KB)
#        - nofile - max number of open files
#        - rss - max resident set size (KB)
#        - stack - max stack size (KB)
#        - cpu - max CPU time (MIN)
#        - nproc - max number of processes
#        - as - address space limit (KB)
#        - maxlogins - max number of logins for this user
#        - maxsyslogins - max number of logins on the system
#        - priority - the priority to run user process with
#        - locks - max number of file locks the user can hold
#        - sigpending - max number of pending signals
#        - msgqueue - max memory used by POSIX message queues (bytes)
#        - nice - max nice priority allowed to raise to values: [-20, 19]
#        - rtprio - max realtime priority
#        - chroot - change root to directory (Debian-specific)
#
#<domain>      <type>  <item>         <value>
#

#*               soft    core            0
#root            hard    core            100000
#*               hard    rss             10000
#@student        hard    nproc           20
#@faculty        soft    nproc           20
#@faculty        hard    nproc           50
#ftp             hard    nproc           0
#ftp             -       chroot          /ftp
#@student        -       maxlogins       4

vicarios	soft	rtprio		-1
vicarios	hard	rtprio		-1


# End of file

```


### TODO ideas

- when answering to an AvailableaStreams service request, also include status of each stream, so the client can update accordingly.
- mark the Sensor class abstract, and then create derived classes for each specific sensor, e.g. Zed, RealSense, USBCam, etc. ([see draft here](https://gitlab.iit.it/vicarios/vicarios_streaming_server_v2/-/blob/main/img/future_plan_ideas_draft.png))




===================================================================================================================

### The text below comes from the original vicarios server repository (it is mostly work from Ajay).

=======
### Surgery Design Issues (Conceptual)

####  The purpose of this document is to help a new user to understand various [design](vicarios_server_design.pdf) decisions

1. Don't create too many threads (**oversubscription**), it will create a lot of context switching which will degrade the perfromance. (Go to 11.20 in[ video](https://www.youtube.com/watch?v=f2nMqNj7vxE))
    * GPU 512-core Volta GPU with Tensor Cores
    * CPU 8-core ARM v8.2 64-bit CPU, 8MB L2 + 4MB L3. So there shouldn't be any problem if we are using 7 child threads.
    * In V2.0 we have more threads due to abstraction.
    * **Idea**: In future, we should use both GPU & CPU and also design wise solutions to address it.
    

2. zedThread will grab the video & pcl from the hardware and store it in the buffer while the streamVideoThread (or streamPclThread) will get the data from the buffer. Now, the question is **how to implement this sharing safely and efficiently?** Reference [.pic](/IMG_20200806_161144716.jpg)
    *  **Idea 1**: To use circular (FIFO) buffer for storing and retriving data. Refer [1](https://embeddedartistry.com/blog/2017/05/17/creating-a-circular-buffer-in-c-and-c/), [2](https://medium.com/@charlesdobson/how-to-implement-a-simple-circular-buffer-in-c-34b7e945d30e)
    *  **Idea 2**: Avoid racing conditions between threads by using mutex. Refer [1](https://www.youtube.com/watch?v=3ZxZPeXPaM4&list=PL5jc9xFGsL8E12so1wlMS0r0hTQoJL74M&index=3)
    *  **Idea 3**: Avoid busy loop waiting by using condition variable in the cosumer thread. Refer [1](https://www.youtube.com/watch?v=13dFggo4t_I&list=PL5jc9xFGsL8E12so1wlMS0r0hTQoJL74M&index=6)
    *  **Idea 4**: Avoid spurious wake of the condition variable in the cosumer thread by using a check fucntion. Refer [1](https://www.youtube.com/watch?v=13dFggo4t_I&list=PL5jc9xFGsL8E12so1wlMS0r0hTQoJL74M&index=6)
    *  **Idea 5**: Avoid manual new and delete by automataing it using sharePtr. Refer [1](https://www.youtube.com/watch?v=UOB7-B2MfwA)
    *  **Idea 6**: Why to use dynamic memory allocation? (first answer is nice!) Refer [1](https://stackoverflow.com/questions/12161774/when-do-i-need-dynamic-memory)
    *  **Issue**: Let us say, there are 2 zed cameras and hence 2 zedThread which will acquire data and store in two circular buffers. Now, the streamVideoThread (or StreamPclThread) has to grab the data from the proper buffer. **How to design it?**

#### Right Now

**18th August 2020**
1. I want to design zedThread and store the the data in the buffer. Then, for the realsense. Refer: [1](https://stackoverflow.com/questions/32637829/threads-writing-to-a-buffer-memory-and-thread-memory)
2. Focusing only on image. then I'll focus on PCL

**19th August 2020**
1. Found a problem with static init of a map Refer: [1](https://www.youtube.com/watch?v=hE77OSTE2J0), [2](https://www.quora.com/How-do-you-initialize-a-static-std-map-int-int-in-C)


Buffer:

1. [Implementing a Thread-Safe Queue using Condition Variables (Updated)](https://www.justsoftwaresolutions.co.uk/threading/implementing-a-thread-safe-queue-using-condition-variables.html)
2. [Thread safe implementation of circular buffer](https://stackoverflow.com/questions/9743605/thread-safe-implementation-of-circular-buffer)
3. [How to implement a circular buffer of cv::Mat objects (OpenCV)?](https://stackoverflow.com/questions/9472880/how-to-implement-a-circular-buffer-of-cvmat-objects-opencv)


**3rd September 2020**

1. Why to iterate the mapOfVideoQueue in Buffer read and write? It can be done once to know the mapright?
	* Even if I iterated once; I'm allocating stack memory (std::queue<cv::Mat> Buffer::qu1, Buffer::qu2, Buffer::qu3, Buffer::qu4, Buffer::qu5, Buffer::qu6, Buffer::qu7, Buffer::qu8, Buffer::qu9, Buffer::qu10;
). This should be avoided. By using heap memory and passing pointers.
2. Use dervide class for zed and rs and derive it from sensor class.
3. Avoid Mutex; since it lowers the performance; Refer [Threading – Mutex vs. Atomic (C++)](http://www.max-sperling.bplaced.net/?p=1759), [comparison-stdmutex-and-stdatomic-performance](https://developernote.com/2017/06/comparison-stdmutex-and-stdatomic-performance/), [Comparing the performance of atomic, spinlock and mutex](http://demin.ws/blog/english/2012/05/05/atomic-spinlock-mutex/)


**Version**

1. GStreamer Core Library version 1.14.5
2. CV Version: 4.1.1
3. PCL Version: 100801
4. Cloud Codec. We are using the commit 3d727f949fee5f9247e6eaeed87642b8da94ceda [commit link](https://github.com/cwi-dis/cwi-pcl-codec/commit/3d727f949fee5f9247e6eaeed87642b8da94ceda) 
