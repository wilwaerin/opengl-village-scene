#include "../nclgl/Window.h"
#include "Renderer.h"

int main()
{
	Window w("My Village", 2560, 1440, true);

	if (!w.HasInitialised())
	{
		return -1;
	}

	Renderer renderer(w);

	if (!renderer.HasInitialised())
	{
		return -1;
	}

	w.LockMouseToWindow(true);
	w.ShowOSPointer(false);

	
	while (w.UpdateWindow() && !Window::GetKeyboard()->KeyDown(KEYBOARD_ESCAPE))
	{
		float dt = w.GetTimer()->GetTimeDeltaSeconds();

		renderer.UpdateScene(dt);
		renderer.RenderScene();
		renderer.SwapBuffers();
	}
	return 0;
}