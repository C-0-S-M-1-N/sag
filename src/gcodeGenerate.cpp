#include <cmath>
#include <format>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "gcodeGenerate.hpp"
#include <iostream>

extern int NAILS;
double offsetX = 0, offsetY = 0;

std::string MoveTo(double radius, double angle){
	std::stringstream ss;
	ss << "G0 X" << offsetX + radius * std::cos(angle) << " Y" << offsetY + radius * std::sin(angle) << '\n';	
	return ss.str();
}

std::string MakeArc(double radiusEnd, double angleEnd, double R){
	std::stringstream ss;
	ss << "G2 X" << offsetX + radiusEnd * std::cos(angleEnd) << " Y" <<
			offsetY + radiusEnd * std::sin(angleEnd) << " R" << R << '\n';
	return ss.str();
}

void writeGcodeToFile(std::string filename, const std::vector<int>& points,
					  double middleRad){
	std::ofstream file(filename);
	double angleStep = 2 * M_PI / NAILS;
	
	file << "G28 X Y\nG90\nG0 Z10\n";

	file << MoveTo(offsetX, offsetY);
	double angle = 0;
	for(int i = 0; i < points.size(); i ++){
		
		angle = angleStep * points[i];

		file << MoveTo(middleRad - 2, angle);
		file << MakeArc(middleRad, angle + angleStep/2.0, 4);
		file << MoveTo(middleRad + 8, angle + angleStep/2.0);
		file << MakeArc(middleRad + 10, angle - angleStep / 2.0, 4);
		file << MoveTo(middleRad - 4, angle - angleStep / 2.0);

		//next point

		if(i == points.size() - 1){
			//TODO: we rached the end, spin a few times to secure the string
			file << "TODO :P\n";
			continue;
		}
		
	}
}

