#ifndef CONSTANTS_H
#define CONSTANTS_H

enum struct parametersEnum
{
    inputFolder = 0,
    mask,
    isDelete,
    outputFolder,
    optionsForRepeatableNames,
    isTimer,
    timerPeriod,
    byteValue,
    totalParameters,
};

// improvised enum for options for repeatable file names
#define REWRITE_FILE 0
#define ADD_MODIFICATOR_TO_NAME 1

#endif // CONSTANTS_H
