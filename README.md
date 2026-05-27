## PointCloudProjector 食用方法

### 1 使用Release软件验证标定结果(Common User)

(1)根据雷达型号下载发布版软件[Releases · ZAGERTECH/PointCloudProjector](https://github.com/ZAGERTECH/PointCloudProjector/releases)。

(2)按下图所示修改CalibResult.csv，将标定结果填入该文件中。

![caf94715ecc2740d3ad67c116956bdd7](https://github.com/user-attachments/assets/00b2d69f-71d2-4624-968e-583d2738bc08)

### 2 拉取工程进行调试(Developer)

(1)拉取此仓库
~~~cmd
git clone https://github.com/ZAGERTECH/PointCloudProjector.git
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

