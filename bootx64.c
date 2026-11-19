/* AluOS 데스크톱 — AluOS.h + AluHTML.h + AluDesk.h */
#define ALUOS_IMPLEMENTATION
#include "AluOS.h"

#define ALUHTML_IMPLEMENTATION
#define ALUHTML_NO_VIEWER          /* 브라우저 창은 AluDesk 의 Cracker Browser 가 맡음 */
#include "AluHTML.h"

#include "AluDesk.h"

OS_INIT(1280, 800)
    FONT("\\EFI\\CarriOS\\Font\\kr.ttf");
    Alu_SetOSName("AluOS");
    Desk_Init(SystemTable);
OS_LOOP()
    Desk_Frame();
OS_RENDER()
