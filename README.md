## PointCloudProjector 食用方法

### 1 使用Release软件验证标定结果(Common User)

(1)根据雷达型号下载发布版软件。

(2)按下图所示修改CalibResult.csv，将标定结果填入该文件中。

<img width="1254" height="318" alt="de093c7d53ba45eeea0bb37068aba5e2" src="https://github.com/user-attachments/assets/190685db-b380-410d-9e92-5b33ef44bb51" />

### 2 拉取工程进行调试(Developer)

(1)拉取此仓库
~~~cmd
git clone https://github.com/Sbhinx/cam_lidar_distance_cpp.git
~~~

(2)将最新release中的depends解压到目录：./depends，目录结构应至少如下：
~~~text
./depends/
├── .keep
├── eigen-3.3.8/
├── nlohmann/
├── opencv/
├── rs_driver/
└── WpdPack_4_1_2/
~~~
(3)编译即可

