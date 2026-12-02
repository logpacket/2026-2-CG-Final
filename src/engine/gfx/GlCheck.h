// Debug 빌드에서 쌓인 GL 오류를 꺼내 출력한다. Release 에서는 아무 일도 하지 않는다.
#pragma once

#ifdef NDEBUG
#define VE_GL_CHECK() static_cast<void>(0)
#else
#define VE_GL_CHECK() checkGlErrors(__FILE__, __LINE__)
#endif

void checkGlErrors(const char* file, int line);
