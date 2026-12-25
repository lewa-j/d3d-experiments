
#include <stdio.h>
#include <dxgi.h>
#include <d3d10.h>
#include <vector>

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
	DXGI_FORMAT fmt = DXGI_FORMAT_R8G8B8A8_UNORM;//DXGI_FORMAT_B8G8R8A8_UNORM

	DWORD style = WS_OVERLAPPEDWINDOW;
	DWORD exStyle = WS_EX_APPWINDOW;
	WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_HREDRAW | CS_VREDRAW, WindowProc, 0L, 0L,
					  GetModuleHandle(nullptr), NULL, NULL, NULL, NULL,
					  TEXT("D3D10TestWin"), NULL };
	RegisterClassEx(&wc);

	RECT winSize = { 0,0,winWidth,winHeight };
	AdjustWindowRectEx(&winSize, style, false, exStyle);

	HWND wnd = CreateWindowEx(exStyle, TEXT("D3D10TestWin"), TEXT("D3D10 Test"),
		style, CW_USEDEFAULT, CW_USEDEFAULT,
		winSize.right - winSize.left, winSize.bottom - winSize.top,
		GetDesktopWindow(), NULL, wc.hInstance, nullptr);
	printf("CreateWindowEx = %p\n", wnd);
	ShowWindow(wnd, SW_SHOWDEFAULT);
	UpdateWindow(wnd);
	HRESULT r;
#if 0
	IDXGIFactory *giFactory = nullptr;
	r = CreateDXGIFactory(IID_IDXGIFactory, (void **)&giFactory);
	Log("%d CreateDXGIFactory %p\n", r, giFactory);
	if (!giFactory)
		return -1;

	for (int ai = 0; ai < 10; ai++)
	{
		IDXGIAdapter *adapter = nullptr;
		r = giFactory->EnumAdapters(ai, &adapter);
		if (r == DXGI_ERROR_NOT_FOUND)
			break;
		Log(" %d IDXGIFactory::EnumAdapters(%d) %p\n", r, ai, adapter);
		if (!adapter)
			continue;
		DXGI_ADAPTER_DESC desc{};
		r = adapter->GetDesc(&desc);
		Log("  %d IDXGIAdapter::GetDesc '%ls'\n", r, desc.Description);

		for (int oi = 0; oi < 10; oi++)
		{
			IDXGIOutput *output = nullptr;
			r = adapter->EnumOutputs(oi, &output);
			if (r == DXGI_ERROR_NOT_FOUND)
				break;
			Log("  %d IDXGIAdapter::EnumOutputs(%d) %p\n", r, oi, output);
			if (!output)
				continue;
			DXGI_OUTPUT_DESC odesc{};
			r = output->GetDesc(&odesc);
			const auto &c = odesc.DesktopCoordinates;
			Log("   %d IDXGIOutput::GetDesc %ls %dx%d\n", r, odesc.DeviceName, c.bottom - c.top, c.right - c.left);
			UINT num = 0;
			r = output->GetDisplayModeList(fmt, 0, &num, nullptr);
			Log("   %d IDXGIOutput::GetDisplayModeList(%d) %d\n", r, fmt, num);
			std::vector<DXGI_MODE_DESC> modes(num);
			r = output->GetDisplayModeList(fmt, 0, &num, modes.data());
			for (int mi = 0; mi < modes.size(); mi++)
			{
				const auto &m = modes[mi];
				Log("    %d: %dx%d %d/%dHz fmt %d\n", mi, m.Width, m.Height, m.RefreshRate.Numerator, m.RefreshRate.Denominator, m.Format);
			}
			output->Release();
		}

		adapter->Release();
	}
#endif
	IDXGIAdapter *adapter = nullptr;
	//r = giFactory->EnumAdapters(0, &adapter);
	//Log("%d IDXGIFactory::EnumAdapters(0) %p\n", r, adapter);

	ID3D10Device *d3dd = nullptr;
#if 0
	r = D3D10CreateDevice(adapter, D3D10_DRIVER_TYPE_HARDWARE, nullptr, 0, D3D10_SDK_VERSION, &d3dd);
	Log("%d D3D10CreateDevice %p\n", r, d3dd);
#else
	DXGI_SWAP_CHAIN_DESC scDesc{};
	scDesc.BufferDesc.Width = 0;//winWidth;
	scDesc.BufferDesc.Height = 0;//winHeight;
	scDesc.BufferDesc.RefreshRate.Numerator = 60;
	scDesc.BufferDesc.RefreshRate.Denominator = 1;
	scDesc.BufferDesc.Format = fmt;
	scDesc.SampleDesc.Count = 1;
	scDesc.SampleDesc.Quality = 0;
	scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	scDesc.BufferCount = 2;
	scDesc.OutputWindow = wnd;
	scDesc.Windowed = TRUE;
	scDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
	scDesc.Flags = 0;

	IDXGISwapChain *swapchain = nullptr;
	r = D3D10CreateDeviceAndSwapChain(adapter, D3D10_DRIVER_TYPE_HARDWARE, nullptr, 0, D3D10_SDK_VERSION, &scDesc, &swapchain, &d3dd);
	Log("%d D3D10CreateDevice device %p swapchain %p\n", r, d3dd, swapchain);

#endif
	if (!d3dd)
	{
		//int c = giFactory->Release();
		//Log("IDXGIFactory Release %d\n", c);
		return -1;
	}

	ID3D10Texture2D *backBuffer = nullptr;
	r = swapchain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
	Log("%d IDXGISwapChain::GetBuffer(%d) %p\n", r, 0, backBuffer);

	if (!backBuffer)
		return -1;

	ID3D10RenderTargetView *renderTarget = nullptr;
	r = d3dd->CreateRenderTargetView(backBuffer, nullptr, &renderTarget);
	Log("%d CreateRenderTargetView %p\n", r, renderTarget);

	int c = 0;
	c = backBuffer->Release();
	Log("ID3D10Texture2D BackBuffer Release %d\n", c);

	if (!renderTarget)
		return -1;

	d3dd->OMSetRenderTargets(1, &renderTarget, nullptr);

	D3D10_VIEWPORT viewport{ 0, 0, winWidth, winHeight, 0, 1 };
	d3dd->RSSetViewports(1, &viewport);

	Log("D3D10GetVertexShaderProfile %s\n", D3D10GetVertexShaderProfile(d3dd));
	Log("D3D10GetPixelShaderProfile %s\n", D3D10GetPixelShaderProfile(d3dd));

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
	ID3D10Blob *shaderErrors = nullptr;
	ID3D10Blob *vsBlob = nullptr;
	r = D3D10CompileShader(vsSrc, strlen(vsSrc), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, &vsBlob, &shaderErrors);
	Log("%d D3D10CompileShader(vs) shader %p errors %p\n", r, vsBlob, shaderErrors);
	if (FAILED(r))
		return -1;

	ID3D10VertexShader *vertexShader = nullptr;
	r = d3dd->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &vertexShader);
	Log("%d CreateVertexShader %p\n", r, vertexShader);
	vsBlob->Release();

	const char *psSrc = R"(
float4 main() : SV_Target
{
	return float4(0.0f, 1.0f, 1.0f, 1.0f);
}
)";

	ID3D10Blob *psBlob = nullptr;
	r = D3D10CompileShader(psSrc, strlen(psSrc), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, &psBlob, &shaderErrors);
	Log("%d D3D10CompileShader(ps) shader %p errors %p\n", r, psBlob, shaderErrors);
	if (FAILED(r))
		return -1;

	ID3D10PixelShader *pixelShader = nullptr;
	r = d3dd->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), &pixelShader);
	Log("%d CreatePixelShader %p\n", r, pixelShader);
	psBlob->Release();

	float color[4] = { 0,0.8,0,0.9 };
	d3dd->ClearRenderTargetView(renderTarget, color);
	
	d3dd->VSSetShader(vertexShader);
	d3dd->PSSetShader(pixelShader);
	d3dd->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	d3dd->Draw(3, 0);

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
		//d3dd->ClearRenderTargetView(renderTarget, color);
		//d3dd->OMSetRenderTargets(1, &renderTarget, nullptr);
		//d3dd->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_POINTLIST);
		//d3dd->Draw(1, 0);
		//r = swapchain->Present(0, 0);
	}

	c = renderTarget->Release();
	Log("ID3D10RenderTargetView Release %d\n", r);
	c = swapchain->Release();
	Log("IDXGISwapChain Release %d\n", c);
	c = d3dd->Release();
	Log("D3DD Release %d\n", c);
	if (adapter)
	{
		c = adapter->Release();
		Log("IDXGIAdapter Release %d\n", c);
	}
	//c = giFactory->Release();
	//Log("IDXGIFactory Release %d\n", c);

	return 0;
}