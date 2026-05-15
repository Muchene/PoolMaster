#ifndef POOL_SHOT_PROCESSOR_H
#define POOL_SHOT_PROCESSOR_H

#include <opencv2/opencv.hpp>
#include <vector>
#include "utils.h"
#include "pool_shot_predictor.h"

struct CalibrationData {
    std::vector<Pt> table_holes;
    cv::Scalar table_hsv;
    bool has_table_hsv;
};

class PoolShotProcessor {
public:
    explicit PoolShotProcessor(const CalibrationData& calibration);
    void process_frame(cv::Mat& frame);

private:
    double table_xmin, table_ymin, table_xmax, table_ymax;
    std::vector<Pt> calibrated_table_holes;
    cv::Scalar table_hsv_lower;
    cv::Scalar table_hsv_upper;
    bool use_table_hsv_mask;
    bool is_moving;

    // State variables (Python: initialized inside the table update block)
    Pt cue_ball_position;
    double cue_ball_radius;
    Pt target_ball_position;
    double target_ball_radius;
    Pt stick_position;
    Pt collision_point;
    Pt predicted_position;
    Pt reflected_predicted_position;
    bool is_ball_in;
    int direction_up;  // -1=None, 0=False, 1=True
    bool prediction_done;
};

#endif // POOL_SHOT_PROCESSOR_H
