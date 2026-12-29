
#include <stdio.h>
#include <d3d11.h>
#include <d3dcompiler.h>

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

	const char *vsSrc = R"(
static const float4 positions[3] = 
{
	float4(0.0, 0.5, 0.5, 1.0),
	float4(0.5, -0.5, 0.5, 1.0),
	float4(-0.5, -0.5, 0.5, 1.0)
};

float4 main(uint vertexId : SV_VertexID) : SV_POSITION
{
	if (vertexId >= 0 && vertexId <= 2)
		return positions[vertexId];
	return float4(0.0f, 0.0f, 0.0f, 1.0f);
}
)";
	ID3DBlob *shaderErrors = nullptr;
	ID3DBlob *vsBlob = nullptr;
	r = D3DCompile(vsSrc, strlen(vsSrc), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &vsBlob, &shaderErrors);
	Log("%d D3DCompile(vs) shader %p errors %p\n", r, vsBlob, shaderErrors);
	if (FAILED(r))
		return -1;

	ID3D11VertexShader *vertexShader = nullptr;
	r = d3dd->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &vertexShader);
	Log("%d CreateVertexShader %p\n", r, vertexShader);
	vsBlob->Release();

	const char *psSrc = R"(
float4 main() : SV_Target
{
	return float4(0.0f, 1.0f, 1.0f, 1.0f);
}
)";

	ID3DBlob *psBlob = nullptr;
	r = D3DCompile(psSrc, strlen(psSrc), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &psBlob, &shaderErrors);
	Log("%d D3DCompile(ps) shader %p errors %p\n", r, psBlob, shaderErrors);
	if (FAILED(r))
		return -1;

	ID3D11PixelShader *pixelShader = nullptr;
	r = d3dd->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &pixelShader);
	Log("%d CreatePixelShader %p\n", r, pixelShader);
	psBlob->Release();

	immCtx->OMSetRenderTargets(1, &renderTarget, nullptr);

	D3D11_VIEWPORT viewport{ 0, 0, (float)winWidth, (float)winHeight, 0, 1 };
	immCtx->RSSetViewports(1, &viewport);

	float color[4] = { 0,0.8f,0,0.9f };
	immCtx->ClearRenderTargetView(renderTarget, color);

	immCtx->VSSetShader(vertexShader, nullptr, 0);
	immCtx->PSSetShader(pixelShader, nullptr, 0);
	immCtx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	immCtx->Draw(3, 0);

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
