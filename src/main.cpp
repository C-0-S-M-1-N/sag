#include "opencv2/core.hpp"
#include "opencv2/highgui.hpp"
#include <iostream>
#include <cmath>
#include <opencv2/opencv.hpp>
#include <unistd.h>
#include <vector>
#include "gcodeGenerate.hpp"

const char* HELP_MSG = 
"USAGE:\n strart [ARGUMENTS...] path/to/image\n\n\n"
"where arguments are:\n"
"\t--opacity -op\n\t\t changes the opacity of the line that is draw in redering (view only), default is 0.3 (out of 1)\n\n"
"\t--nails -n\n\t\t changes the number of nails used for making the string art, default 200 nails\n\n"
"\t--lineWeight, -lw\n\t\t changes the darkness the line makes on the image, default 0.1 (out of 1)\n\n"
"\t--lines, -l\n\t\t number of strings used to make the image, default\n\n"
"\t--size, -s\n\t\t diameter of the image in pixels, default is 500px\n\n"
"\t--center, -c\n\t\t center of the images that is made in string art (x y), default is size/2 size/2\n\n"
"\t--output -o\n\t\t output file for gcode, default \"output.gcode\"\n\n"
;


int res = 500;
int NAILS = 200;
std::string Output = "output.gcode";

// Helper to calculate score using precalculated vector
double getLineScoreDark(const std::vector<cv::Point2i>& linePts, const cv::Mat& img) {
    if (linePts.empty()) return 0;
    double darkSum = 0;
    for (const auto& pt : linePts) {
        darkSum += 1 - (img.at<float>(pt.y, pt.x));
    }
    return darkSum / linePts.size();
}
double getLineScoreLight(const std::vector<cv::Point2i>& linePts, const cv::Mat& img) {
    if (linePts.empty()) return 0;
    double lightSum = 0;
    for (const auto& pt : linePts) {
        lightSum += (1 - img.at<float>(pt.y, pt.x));
    }
    return lightSum / linePts.size();
}

// Helper to "remove" darkness from the target
void removeLineFromTarget(const std::vector<cv::Point2i>& linePts, cv::Mat& img, float weight) {
    for (const auto& pt : linePts) {
        float val = img.at<float>(pt.y, pt.x) + weight;
        img.at<float>(pt.y, pt.x) = std::min(1.f, val);
    }
}

// Generic Bresenham to fill a vector
void calculateLinePts(std::vector<cv::Point2i>& pts, int x1, int y1, int x2, int y2) {
    int dx = std::abs(x2 - x1), dy = std::abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1, sy = (y1 < y2) ? 1 : -1;
    bool isSteep = dy > dx;
    if (isSteep) std::swap(dx, dy);
    int p = 2 * dy - dx;
    int x = x1, y = y1;
    for (int i = 0; i <= dx; i++) {
        pts.push_back({x, y});
        if (p >= 0) {
            if (isSteep) x += sx; else y += sy;
            p -= 2 * dx;
        }
        if (isSteep) y += sy; else x += sx;
        p += 2 * dy;
    }
}

float lineOpacity = 0.3;
float lineWeight = 0.1;
int totalLines = 1000;
std::string filename;
int sx = -1, sy = -1;

void parseInput(int argc, char** argv){
	for(int i = 1; i < argc; i ++){
		if(!strcmp(argv[i], "--opacity") || !strcmp(argv[i], "-op"))
			lineOpacity = std::stof(argv[++i]);		
		else if(!strcmp(argv[i], "--nails") || !strcmp(argv[i], "-n"))
			NAILS = std::stoi(argv[++i]);
		else if(!strcmp(argv[i], "--lineWeigth") || !strcmp(argv[i], "-lw"))
		 	lineWeight = std::stof(argv[++i]);
		else if(!strcmp(argv[i], "--lines") || !strcmp(argv[i], "-l"))
			totalLines = std::stoi(argv[++i]);
		else if(!strcmp(argv[i], "--size") || !strcmp(argv[i], "-s"))
			res = std::stoi(argv[++i]);
		else if(!strcmp(argv[i], "--center") || !strcmp(argv[i], "-c"))
			sy = std::stoi(argv[++i]), sx = std::stoi(argv[++i]);
		else if(!strcmp(argv[i], "--output") || !strcmp(argv[i], "-o"))
			Output = argv[++i];
		else if(argv[i][0] == '-'){
			std::cout << "Unknown argument \'" << argv[i] << "\', use `" << argv[0] << " --help`\n";
			exit(-1);
		}
		else filename = argv[i];
	}
	if(sx == -1 || sy == -1) sx = res / 2, sy = res / 2;
}

int main(int argc, char** argv) {
	if(argc == 1 || !strcmp(argv[1], "--help") || !strcmp(argv[1], "-h")){
		std::cout << HELP_MSG;
		return 0;
	}
	parseInput(argc, argv);

	std::cout << "Making string art for image: " << filename << '\n';
	std::cout << "LineWeigth: " << lineWeight << '\n';
	std::cout << "LineOpacity: " << lineOpacity << '\n';
	std::cout << "Nails: " << NAILS << '\n';
	std::cout << "Lines: " << totalLines << '\n';
	std::cout << "Center: " << sx << ' ' << sy << '\n';
	std::cout << "Size: " << res << "px" << '\n';
	std::cout << "OutputFile: " << Output << '\n';

    cv::Mat imgRaw = cv::imread(filename, cv::IMREAD_GRAYSCALE);
    if(imgRaw.empty()) return -1;

    cv::Mat target;
    cv::resize(imgRaw, target, cv::Size(res, res));
    target.convertTo(target, CV_32F, 1.0 / 255.0);
    
    cv::Mat cropped = cv::Mat::ones(res, res, CV_32F); // Start white
    cv::Point2f center(sx, sy);
    for(int y=0; y<res; y++) {
        for(int x=0; x<res; x++) {
            float dist = std::sqrt(std::pow(x-res/2, 2) + std::pow(y-res/2, 2));
            if(dist < res/2 - 1) cropped.at<float>(y,x) = target.at<float>(y,x);
        }
    }

    std::vector<std::vector<cv::Point2i>> lineMatrix(NAILS * NAILS);
    std::vector<cv::Point2i> nailCoords;
    for(int i=0; i<NAILS; i++) {
        double angle = 2 * M_PI * i / NAILS;
        nailCoords.push_back({
            int(std::cos(angle) * (res/2-1) + res/2),
            int(std::sin(angle) * (res/2-1) + res/2)
        });
    }

    for(int i=0; i<NAILS; i++) {
        for(int j=0; j<NAILS; j++) {
            if(i == j) continue;
            calculateLinePts(lineMatrix[i * NAILS + j], nailCoords[i].x, nailCoords[i].y, nailCoords[j].x, nailCoords[j].y);
        }
    }

    // 3. Greedy Loop
    cv::Mat result = cv::Mat::ones(res, res, CV_32F); // Result canvas (Black)
    int currentNail = 0;
	std::vector<int> nailSequence;

    for(int i=0; i<totalLines; i++) {
        int bestNail = -1;
        double maxScore = -1;

		nailSequence.push_back(currentNail);

        for(int nextNail=0; nextNail<NAILS; nextNail++) {
//             if(std::abs(currentNail - nextNail) < 10) continue;

            double s = getLineScoreDark(lineMatrix[currentNail * NAILS + nextNail], cropped);
            if(s > maxScore) {
                maxScore = s;
                bestNail = nextNail;
            }
			
        }

        if(bestNail != -1) {
            removeLineFromTarget(lineMatrix[currentNail * NAILS + bestNail], cropped, lineWeight);
			cv::Mat overlay = result.clone();
            
            cv::line(overlay, nailCoords[currentNail], nailCoords[bestNail], cv::Scalar(0), 1, cv::LINE_AA);
			cv::addWeighted(overlay, lineOpacity, result, 1 - lineOpacity, 0, result);
            
            currentNail = bestNail;
        }

        if(i % 50 == 0) {
            cv::imshow("String Art Progress", result);
			cv::waitKey(1);
        }
    }
	cv::imshow("Initial", imgRaw);
    cv::waitKey(0);
	
	writeGcodeToFile(Output, nailSequence, 186 / 2.0);
    return 0;
}
