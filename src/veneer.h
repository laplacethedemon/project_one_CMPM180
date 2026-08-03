/* veneer.h -- the friendly interface.
 *
 * Every long, honest name in SDL and OpenGL is renamed here to something
 * short and unreadable, so that the machinery downstream fits inside the
 * shape of the word it serves. The interface you are shown is small and
 * smooth. The thing underneath it is not.
 *
 * (Practical version: src/main.cpp lays its tokens inside stencil letterforms
 * whose widest stroke is 11 columns, so no token in the program may be longer
 * than 11 characters. These aliases buy that headroom.)
 */

#ifndef VENEER_H
#define VENEER_H

/* types and keywords */
#define S static
#define F float
#define I int
#define U unsigned
#define CC const char *

/* std */
#define M std::sin
#define N std::cos
#define W std::sqrt
#define O std::floor

/* immediate-mode drawing */
#define B glBegin(GL_QUADS)
#define E glEnd()
#define V glVertex3f
#define K glColor3f
#define P glPushMatrix()
#define Q glPopMatrix()
#define X glTranslatef
#define Y glScalef
#define G glRotatef

/* pipeline state */
#define EN glEnable
#define DT GL_DEPTH_TEST
#define FG GL_FOG
#define FI glFogi
#define FV glFogfv
#define FF glFogf
#define FM GL_FOG_MODE
#define X2 GL_EXP2
#define FC GL_FOG_COLOR
#define FD GL_FOG_DENSITY
#define CL glClearColor
#define CR glClear
#define CB (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)
#define VP glViewport
#define MM glMatrixMode
#define PJ GL_PROJECTION
#define MV GL_MODELVIEW
#define LI glLoadIdentity
#define FR glFrustum

/* the window and the loop */
#define WN SDL_Window
#define SI SDL_Init
#define IV SDL_INIT_VIDEO
#define SA SDL_GL_SetAttribute
#define DS SDL_GL_DEPTH_SIZE
#define DB SDL_GL_DOUBLEBUFFER
#define CW SDL_CreateWindow
#define WC SDL_WINDOWPOS_CENTERED
#define WO SDL_WINDOW_OPENGL
#define WR SDL_WINDOW_RESIZABLE
#define CX SDL_GL_CreateContext
#define SV SDL_GL_SetSwapInterval
#define EV SDL_Event
#define PE SDL_PollEvent
#define QT SDL_QUIT
#define KD SDL_KEYDOWN
#define ES SDLK_ESCAPE
#define KQ SDLK_q
#define GT SDL_GetTicks
#define GD SDL_GL_GetDrawableSize
#define SW SDL_GL_SwapWindow
#define SQ SDL_Quit

/* constants too wide to write in the open */
#define TAU 6.2831853f
#define TW 2147483648.f
#define HA 73856093
#define HB 19349663
#define HC 15731u
#define HD 789221u
#define HE 1376312589u
#define HM 0x7fffffffu

#endif
