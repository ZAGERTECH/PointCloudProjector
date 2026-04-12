#include "ReadCSV.h"
#include "rapidcsv.h"
#include <iostream>

bool readCSVToEigen(const std::string& filename, Eigen::MatrixXf& MatrixK, 
					Eigen::MatrixXf& MatrixLidar2Cam, int& CamId) {
	try {
		//LabelParams(-1, -1)：禁用标题行/标题列，所有行列均视为数据，避免首行被跳过。
		rapidcsv::Document doc(filename, rapidcsv::LabelParams(-1, -1));

		int rows = static_cast<int>(doc.GetRowCount());
		int cols = static_cast<int>(doc.GetColumnCount()); // 取第0行的列数

		if (rows == 0 || cols == 0) {
			std::cerr << "CSV file is empty." << std::endl;
			return false;
		}

		// for K 3x3
		int KRow = static_cast<int>(MatrixK.rows());
		int KCol = static_cast<int>(MatrixK.cols());
		for (int i = 0; i < KRow; i++) {
			std::vector<float> row = doc.GetRow<float>(i);
			int rowCols = static_cast<int>(row.size());
			if (rowCols != KCol) {
				std::cerr << "Row " << i+1 << " has " << rowCols << " columns, expected " << KRow << std::endl;
				return false;
			}
			MatrixK.row(i) = Eigen::Map<Eigen::RowVectorXf>(row.data(), rowCols);
		}
		// for Lidar2Cam 3x4
		int L2CRow = static_cast<int>(MatrixLidar2Cam.rows());
		int L2CCol = static_cast<int>(MatrixLidar2Cam.cols());
		for (int i = KRow; i < KRow + L2CRow; i++) {
			std::vector<float> row = doc.GetRow<float>(i);
			int rowCols = static_cast<int>(row.size());
			if (rowCols != L2CCol) {
				std::cerr << "Row " << i+1 << " has " << rowCols << " columns, expected " << L2CCol << std::endl;
				return false;
			}
			MatrixLidar2Cam.row(i - KRow) = Eigen::Map<Eigen::RowVectorXf>(row.data(), rowCols);
		}
		// for CamId 1x1
		std::vector<float> row = doc.GetRow<float>(KRow + L2CRow);
		int rowCols = static_cast<int>(row.size());
		if (rowCols != 1) {
			std::cerr << "Row " << KRow + L2CRow +1 << " has " << rowCols << " columns, expected 1" << std::endl;
			return false;
		}
		CamId = static_cast<int>(row[0]);

		return true; // 成功时返回 true
	}
	catch (const std::exception& e) {
		std::cerr << "Error reading CSV file: " << e.what() << std::endl;
		return false; // 失败时返回 false
	}
}
