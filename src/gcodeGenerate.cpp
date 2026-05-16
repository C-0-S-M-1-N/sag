#include <cmath>
#include <format>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "gcodeGenerate.hpp"
#include <iostream>

struct PolarPoint{
	double angle;
	double size;
	double getX(){ return size * std::cos(angle); }
	double getY(){ return size * std::sin(angle); }
};

extern int NAILS;
double offsetX = 134, offsetY = 117.5;
double height = 10;

std::string MoveTo(PolarPoint point, double Z = 20, double F = 6000){
	std::stringstream ss;
	ss << "G0 ";
	ss << "X" << point.getX() + offsetX << ' ';
	ss << "Y" << point.getY() + offsetY << ' ';
	ss << "Z" << Z << '\n';
	return ss.str();
}

std::string MoveArcClk(PolarPoint endPoint, double R, double F = 3000){
	std::stringstream ss;
	ss << "G2 ";
	ss << "X" << endPoint.getX() + offsetX << ' ';
	ss << "Y" << endPoint.getY() + offsetY << ' ';
	ss << "R" << R << ' ';
	ss << "F" << F << '\n';

	return ss.str();
}

std::string MoveArcTrig(PolarPoint endPoint, double R, double F = 3000){
	std::stringstream ss;
	ss << "G3 ";
	ss << "X" << endPoint.getX() + offsetX << ' ';
	ss << "Y" << endPoint.getY() + offsetY << ' ';
	ss << "R" << R << ' ';
	ss << "F" << F << '\n';

	return ss.str();
}




void writeGcodeToFile(std::string filename, const std::vector<int>& points,
					  double middleRad){
	std::ofstream file(filename);
	double angleStep = 2 * M_PI / NAILS;
	double halfStep = angleStep / 2.0;

	file << "; initial home\n";
	file << "G21 ; set units to mm \n";
	file << "G90 ; absolute units\n";
	file << "M107 ; turn off fan\n";
	file << "M104 S0 ; turn off hot end\n";
	file << "M140 S0 ; turn off bed heater\n";
	file << "G28 X Y ; home X and Y axies \n\n";

	file << "G1 Z20\n";
	file << "G1 X" << offsetX << " Y" << offsetY << " ; move to middle\n";

	file << "; --- Custom movement speeds ---\n";
	file << "G1 F3000 ; 3000 mm/min = 50 mm / s\n";
	file << "\n\n";
	

	
	double angle;
	for(int i = 0; i < points.size(); i ++){
		angle = angleStep * points[i];
		
		PolarPoint enterNail = {.angle = angle + halfStep, .size = middleRad - 6};
		PolarPoint startCurve = {.angle = angle + halfStep, .size = middleRad + 8};
		PolarPoint endCurve = {.angle = angle - halfStep, .size = middleRad + 8};
		PolarPoint exitNail = {.angle = angle - halfStep, .size = middleRad - 6};
		double dist = std::sqrt(
							std::pow(startCurve.getX() - endCurve.getX(), 2) +
							std::pow(startCurve.getY() - endCurve.getY(), 2)
						);
		
		file << MoveTo(enterNail);
		file << MoveTo(startCurve, 10);
		file << MoveArcClk(endCurve, dist / 2 + 0.1);
		file << MoveTo(exitNail);
		

	}

	file << "M84 ; disable stepper motors \n";
}

