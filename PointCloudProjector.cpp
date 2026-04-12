#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <opencv2/opencv.hpp>
#include "RSLidar.h"
#include "CameraCV.h"
#include "ReadCSV.h"


// 全局变量和缓冲区（示例，实际根据你的结构调整）
cv::Mat g_cam_frame;
std::mutex cam_mtx;
std::atomic<bool> g_isCamReady(false);
std::condition_variable camflow;

// 点云相关的缓冲区和变量参考你的原有代码
// 这里只举例左摄像头的点云像素缓冲区
Eigen::MatrixXf g_point_cloud_p_left; // 投射到左摄像头的像素坐标
std::mutex pcd_mtx;
std::atomic<bool> g_isPointCloudDataflowReady(false);

cv::Mat cropImageCenter(const cv::Mat& src, int crop_width, int crop_height) {

	/**
	  * @brief 从输入图片中心裁切指定分辨率的图片
	  * @param src 原始图片
	  * @param crop_width 裁切目标宽度
	  * @param crop_height 裁切目标高度
	  * @return 裁切后的图片
	*/


	// 原始分辨率
	int src_width = src.cols;
	int src_height = src.rows;

	// 如果目标分辨率大于等于原始分辨率，直接返回原图
	if (crop_width >= src_width && crop_height >= src_height)
		return src.clone();

	// 计算裁切区域左上角坐标，使裁切框居中
	int x = max(0, (src_width - crop_width) / 2);
	int y = max(0, (src_height - crop_height) / 2);

	// 限制裁切宽高不越界
	int w = min(crop_width, src_width - x);
	int h = min(crop_height, src_height - y);

	cv::Rect roi(x, y, w, h);
	return src(roi).clone();
}


// 摄像头图像读取线程
void camReader(int cam_id = 0) {
    cv::VideoCapture cap(cam_id);
    if (!cap.isOpened()) {
        std::cerr << "Camera open failed!" << std::endl;
        return;
    }
	// 设置分辨率
	// 这里的值大于最大CMOS分辨率即可
	cap.set(cv::CAP_PROP_FRAME_WIDTH, 9999);
	cap.set(cv::CAP_PROP_FRAME_HEIGHT, 9999);


    while (true) {
        cv::Mat frame;
        cap >> frame;
        if (frame.empty()) continue;
        {
            std::lock_guard<std::mutex> lock(cam_mtx);
            g_cam_frame = frame.clone();
            g_isCamReady = true;
        }
        camflow.notify_one();
        std::this_thread::sleep_for(std::chrono::milliseconds(10)); // 控制频率
    }
}

// 点云生产者线程
void pointCloudWorker(const Eigen::MatrixXf& K, const Eigen::MatrixXf& lidar_to_cam) {
	/*
		用以读取点云数据、投射，作为生产者的角色生产点云信息
	*/

	std::cout << "K (" << K.rows() << "x" << K.cols() << "):\n" << K << std::endl;
	std::cout << "lidar_to_cam (" << lidar_to_cam.rows() << "x" << lidar_to_cam.cols() << "):\n" << lidar_to_cam << std::endl;

	// //相机内参矩阵K
	// Eigen::MatrixXf K(3, 3);
	// K << 3237.70680921947, 0.0000000000000, 957.3525426928660,
	// 	0.0000000000000, 3225.58406105305, 412.7534067739940,
	// 	0.0000000000000, 0.0000000000000, 1.0000000000000;
	//
	// // 雷达坐标系到相机坐标系的变换矩阵lidar_to_cam
	// Eigen::MatrixXf lidar_to_cam(3, 4); 
	// lidar_to_cam << 0.0000000000000, -1.0000000000000, 0.0000000000000, 0.00683997466209416,
	// 	0.0000000000000, 0.0000000000000, -1.0000000000000, -0.0806641627102437,
	// 	1.0000000000000, 0.0000000000000, 0.0000000000000, 0.0807125919255965;

	//这两个参数对应标定的结果


	using namespace robosense::lidar;

	bool to_exit_process = false;
	bool STAY = true;

	RS_TITLE << "------------------------------------------------------" << RS_REND;
	RS_TITLE << "            RS_Driver Core Version: v" << getDriverVersion() << RS_REND;
	RS_TITLE << "------------------------------------------------------" << RS_REND;

	RSDriverParam param;                  ///< Create a parameter object
	param.input_type = InputType::ONLINE_LIDAR;
	//param.input_param.msop_port = 2410;   ///< Set the lidar msop port number, the default is 6699 MSOP数据包的端口配置
	//param.input_param.difop_port = 2411;  ///< Set the lidar difop port number, the default is 7788 DIFOP数据包的端口配置

	param.input_param.msop_port = 6699;
	param.input_param.difop_port = 7788;

	param.lidar_type = LidarType::RSHELIOS_16P;   ///< Set the lidar type. Make sure this type is correct 雷达型号
	// param.print();

	LidarDriver<PointCloudMsg> driver;               ///< Declare the driver object
	driver.regPointCloudCallback(driverGetPointCloudFromCallerCallback, driverReturnPointCloudToCallerCallback); ///< Register the point cloud callback functions
	driver.regExceptionCallback(exceptionCallback);  ///< Register the exception callback function  注册异常反馈，那些报错码就是从这来的
	if (!driver.init(param))                         ///< Call the init function
	{
		RS_ERROR << "Driver Initialize Error..." << RS_REND;
		return;
	}
	driver.start();  ///< The driver thread will start 这好像可以有布尔返回值但是他没用，可能是前面用init()方法就能检测异常吧。
	RS_DEBUG << "RoboSense Lidar-Driver start......" << RS_REND;

	std::shared_ptr<PointCloudMsg> msg;
	Eigen::MatrixXf rawPointCloud;


	while (!to_exit_process) {

		msg = stuffed_cloud_queue.popWait(); // 从stuffed_cloud_queue中取出一个msg实例

		if (msg.get() == NULL) {
			continue;
		}


		//将msg转化为eigen矩阵
		rawPointCloud = convertPointCloudToEigenMatrix(msg);

		//进行点云投射(分别投射到左摄像头和右摄像头)
		auto pcdResult = lidarToPixel(rawPointCloud, lidar_to_cam, K);

		//更新point_cloud_l，双缓冲机制原理见readFramePipe()中，其相应位置有介绍
		writeSharedVariable(std::get<0>(pcdResult), g_point_cloud_l_buffers.buffer1, g_point_cloud_l_buffers.buffer2, g_point_cloud_l_buffers.using_buffer1, mtx);

		//更新point_cloud_c，双缓冲机制原理见readFramePipe()中，其相应位置有介绍
		writeSharedVariable(std::get<1>(pcdResult), g_point_cloud_c_buffers_left.buffer1, g_point_cloud_c_buffers_left.buffer2, g_point_cloud_c_buffers_left.using_buffer1, mtx);

		//更新point_cloud_p，双缓冲机制原理见readFramePipe()中，其相应位置有介绍
		writeSharedVariable(std::get<2>(pcdResult), g_point_cloud_p_buffers_left.buffer1, g_point_cloud_p_buffers_left.buffer2, g_point_cloud_p_buffers_left.using_buffer1, mtx);



		if (g_isPointCloudDataflowReady == false) {

			// 获取锁，确保对条件的安全修改
			std::lock_guard<std::mutex> lock(mtx);
			// 修改g_isPointCloudDataflowReady条件
			g_isPointCloudDataflowReady = true;
			//通知唤醒阻塞线程
			dataflow.notify_one();

		}

	}

}

// 后处理线程：在摄像头图像上绘制点云
void consumer() {

	/*
		用以读取图像和点云数据，在图像上绘制点云，作为消费者的角色消费图像和点云信息
	*/


	// 这个分辨率要和标定时的分辨率一致
	const int WIDTH = 1920;
	const int HEIGHT = 1080;

	// 等待摄像头和点云都准备好
	{
		std::unique_lock<std::mutex> cam_lock(cam_mtx);
		camflow.wait(cam_lock, [] { return g_isCamReady.load(); });
	}
	{
		std::unique_lock<std::mutex> pcd_lock(pcd_mtx);
		dataflow.wait(pcd_lock, [] { return g_isPointCloudDataflowReady.load(); });
	}

	// 复制图像和点云缓冲区，避免锁住太久
	cv::Mat img;
	Eigen::MatrixXf pcd_pixel;

    while (true) {
        {
            std::lock_guard<std::mutex> cam_lock(cam_mtx);
            img = g_cam_frame.clone();
        }
        {
            std::lock_guard<std::mutex> pcd_lock(pcd_mtx);
			readSharedVariable(pcd_pixel, g_point_cloud_p_buffers_left.buffer1, g_point_cloud_p_buffers_left.buffer2, g_point_cloud_p_buffers_left.using_buffer1, mtx);
        }

		// 裁剪图片中心区域
		// 注意这个一定要是标定的时候用的分辨率
		img = cropImageCenter(img, WIDTH, HEIGHT);

		//初始化中间变量
		Eigen::VectorXf u_v;
		//画点云
		for (int j = 0; j < pcd_pixel.rows(); ++j) {
			u_v = pcd_pixel.row(j);
			cv::circle(img, cv::Point(int(u_v[0]), int(u_v[1])), 3, cv::Scalar(0, 255, 0), -1);
		}

		cv::resize(img, img, cv::Size(WIDTH / 2, HEIGHT / 2)); // 调整显示窗口大小
        cv::imshow("PointCloud Overlay", img);
        if (cv::waitKey(1) == 27) break; // 按ESC退出

        // 标记已消费
        g_isCamReady = false;
        g_isPointCloudDataflowReady = false;
    }
}

int main() {
	Eigen::MatrixXf K(3, 3);
	Eigen::MatrixXf lidar_to_cam(3, 4);
	int CamId;
	if (readCSVToEigen("CalibResult.csv", K, lidar_to_cam, CamId) == false) {
		std::cout << "Error in CSV file" << std::endl;
		return 1;
	}
	else {
		std::cout << "Read CSV file successful" << std::endl;
	}
    std::thread lidar_thread(pointCloudWorker, K, lidar_to_cam);
	std::thread cam_thread(camReader, CamId); //注意摄像头ID需要根据实际情况调整
    std::thread consumer_thread(consumer);

    lidar_thread.join();
    cam_thread.join();
    consumer_thread.join();

    return 0;
}