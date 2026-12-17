#ifndef GENERATOR_PANEL_H
#define GENERATOR_PANEL_H

#include "result.h"

ResultT GeneratorPanel_Select(void);
ResultT GeneratorPanel_Deselect(void);
ResultT GeneratorPanel_Adjust(int direction);
ResultT GeneratorPanel_Draw(void);

#endif
