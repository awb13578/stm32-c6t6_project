#ifndef AQUARIUM_H
#define AQUARIUM_H

#ifdef __cplusplus
extern "C" {
#endif

void Aquarium_Init(void);
void Aquarium_DropFood(void);
void Aquarium_Update(void);
void Aquarium_Render(void);

#ifdef __cplusplus
}
#endif

#endif
