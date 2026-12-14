#include "DummyRenderingPanel.hpp"

DummyRenderingPanel::DummyRenderingPanel(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
	: RenderingPanel(parent, winid, pos, size, style, name)
{
}

//////////////////////////////////////

void DummyRenderingPanel::ClearData()
{
}

void DummyRenderingPanel::Render()
{
}
