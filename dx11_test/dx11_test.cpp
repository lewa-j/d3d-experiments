
#include <stdio.h>
#include <d3d11.h>

#define Log printf

LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}

	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

int main(int argc, const char **argv)
{
	int winWidth = 640;
	int winHeight = 480;

	DWORD style = WS_OVERLAPPEDWINDOW;
	DWORD exStyle = WS_EX_APPWINDOW;
	WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_HREDRAW | CS_VREDRAW, WindowProc, 0L, 0L,
					  GetModuleHandle(nullptr), NULL, NULL, NULL, NULL,
					  TEXT("D3D11TestWin"), NULL };
	RegisterClassEx(&wc);

	RECT winSize = { 0,0,winWidth,winHeight };
	AdjustWindowRectEx(&winSize, style, false, exStyle);

	HWND wnd = CreateWindowEx(exStyle, TEXT("D3D11TestWin"), TEXT("D3D11 Test"),
		style, CW_USEDEFAULT, CW_USEDEFAULT,
		winSize.right - winSize.left, winSize.bottom - winSize.top,
		GetDesktopWindow(), NULL, wc.hInstance, nullptr);
	printf("CreateWindowEx = %p\n", wnd);
	ShowWindow(wnd, SW_SHOWDEFAULT);
	UpdateWindow(wnd);

	HRESULT r = 0;
	IDXGIAdapter *adapter = nullptr;
	DXGI_SWAP_CHAIN_DESC scDesc{};
	scDesc.BufferDesc.Width = 0;
	scDesc.BufferDesc.Height = 0;
	scDesc.BufferDesc.RefreshRate.Numerator = 60;
	scDesc.BufferDesc.RefreshRate.Denominator = 1;
	scDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	scDesc.SampleDesc.Count = 1;
	scDesc.SampleDesc.Quality = 0;
	scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	scDesc.BufferCount = 2;
	scDesc.OutputWindow = wnd;
	scDesc.Windowed = TRUE;
	scDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
	scDesc.Flags = 0;

	IDXGISwapChain *swapchain = nullptr;
	D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_1_0_GENERIC;
	ID3D11Device *d3dd = nullptr;
	ID3D11DeviceContext *immCtx = nullptr;
	r = D3D11CreateDeviceAndSwapChain(adapter, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &scDesc, &swapchain, &d3dd, &featureLevel, &immCtx);
	Log("%d D3D11CreateDeviceAndSwapChain device %p swapchain %p ctx %p level %X\n", r, d3dd, swapchain, immCtx, featureLevel);

	if (!d3dd)
		return -1;

	ID3D11RenderTargetView *renderTarget = nullptr;
	{
		ID3D11Texture2D *backBuffer = nullptr;
		r = swapchain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
		Log("%d IDXGISwapChain::GetBuffer(%d) %p\n", r, 0, backBuffer);

		if (!backBuffer)
			return -1;

		r = d3dd->CreateRenderTargetView(backBuffer, nullptr, &renderTarget);
		Log("%d CreateRenderTargetView %p\n", r, renderTarget);

		int c = backBuffer->Release();
		Log("ID3D11Texture2D BackBuffer Release %d\n", c);
	}

	if (!renderTarget)
		return -1;

	float color[4] = { 0,0.8,0,0.9 };
	immCtx->ClearRenderTargetView(renderTarget, color);

	r = swapchain->Present(0, 0);
	Log("%d IDXGISwapChain::Present\n", r);

	while (true)
	{
		MSG msg;
		ZeroMemory(&msg, sizeof(msg));

		while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		if (msg.message == WM_QUIT)
			break;
		if (GetAsyncKeyState(VK_ESCAPE))
			PostQuitMessage(0);
		//render & present
	}

	int c = 0;
	c = immCtx->Release();
	Log("ID3D11DeviceContext Release %d\n", c);
	c = swapchain->Release();
	Log("IDXGISwapChain Release %d\n", c);
	c = d3dd->Release();
	Log("D3DD Release %d\n", c);

	return 0;
}
