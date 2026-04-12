#pragma once
#ifndef READCSV_H
#define READCSV_H
	
#include <Eigen/Dense>
#include "rapidcsv.h"

bool readCSVToEigen(const std::string& filename, Eigen::MatrixXf& MatrixK,
	Eigen::MatrixXf& MatrixLidar2Cam, int& CamId);

#endif
