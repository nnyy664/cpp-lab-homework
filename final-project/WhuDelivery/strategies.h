#pragma once
#include "search.h"

enum class TieBreak{ TotalOnly, FewerSteps, MoreSteps };

Result astarWithTieBreak(const Grid &grid, Point start, Point goal, TieBreak rule);
