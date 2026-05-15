#ifndef UTILS_H
#define UTILS_H

#include <vector>
#include <cmath>
#include <utility>
#include <array>
#include <opencv2/opencv.hpp>

using Pt = std::pair<double, double>;
using Side = std::array<Pt, 2>;  // matches Python's np.array([[x1,y1],[x2,y2]])
using TableLimits = std::array<double, 4>;  // [xmin, ymin, xmax, ymax]

double calculate_distance(const Pt& point1, const Pt& point2);

std::pair<Pt, Pt> extend_line(const Pt& point1, const Pt& point2,
                              const TableLimits& limits);

std::vector<Pt> get_line_points(const Pt& point1, const Pt& point2);

std::pair<double, double> get_slope_intercept(const Pt& point1, const Pt& point2);

Pt get_line_intersection(const Pt& point1, const Pt& point2,
                         const Pt& point3, const Pt& point4);

// Returns (intersection_point, side) — if no intersection, intersection_point has NaN values
std::pair<Pt, Side> check_line_intersection(const Pt& start_point, const Pt& end_point,
                                            const std::vector<Side>& table_sides,
                                            const TableLimits& table_limits,
                                            double offset = 1.0);

std::pair<Pt, Pt> reflect_line(const Pt& point1, const Pt& point2,
                               const Pt& point3, const Pt& point4);

#endif // UTILS_H
