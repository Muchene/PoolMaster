#ifndef POOL_SHOT_PREDICTOR_H
#define POOL_SHOT_PREDICTOR_H

#include <opencv2/opencv.hpp>
#include <vector>
#include "utils.h"

struct FindCueBallStickResult {
    Pt cue_ball_center;
    double cue_ball_radius;
    Pt stick;
    int direction_up;  // -1=None, 0=False, 1=True
};

struct DetectTargetBallsResult {
    Pt ball;
    double ball_radius;
};

struct MakePredictionResult {
    Pt predicted_position;
    Pt reflected_predicted_position;
    bool is_ball_in;
};

cv::Mat find_table(const cv::Mat& image);

std::vector<Pt> find_table_holes(const cv::Mat& image);

FindCueBallStickResult find_cue_ball_stick(const cv::Mat& image);

DetectTargetBallsResult detect_target_balls(const cv::Mat& image, const std::vector<Pt>& excluded);

Pt get_collision_point(const Pt& cue_ball_position,
                       double cue_ball_radius,
                       const Pt& target_ball_position,
                       double target_ball_radius,
                       const Pt& stick_position,
                       const TableLimits& table_limits,
                       bool direction_up);

Pt predict_final_position(const Pt& target_ball_position,
                          double target_ball_radius,
                          const Pt& collision_point,
                          const std::vector<Side>& table_sides,
                          const TableLimits& table_limits,
                          bool direction_up);

bool check_ball_in(const Pt& predicted_point, const std::vector<Pt>& table_holes, double hole_radius = 24.0);

MakePredictionResult make_prediction(const Pt& target_ball_position,
                                     const Pt& collision_point,
                                     const std::vector<Side>& table_sides_up,
                                     const std::vector<Side>& table_sides_down,
                                     const TableLimits& table_limits,
                                     const std::vector<Pt>& table_holes,
                                     bool direction_up);

void draw_prediction(cv::Mat& frame,
                     const Pt& cue_ball_position,
                     double cue_ball_radius,
                     const Pt& collision_point,
                     const Pt& predicted_position,
                     const Pt& reflected_predicted_position,
                     bool is_ball_in,
                     const TableLimits& table_limits);

#endif // POOL_SHOT_PREDICTOR_H
