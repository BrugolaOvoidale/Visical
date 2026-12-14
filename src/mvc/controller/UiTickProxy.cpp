#include "UiTickProxy.hpp"


UiTickProxy::UiTickProxy(std::function<void(void)> cb)
    : callback_(std::move(cb)),
    timer_(this)
{
}

UiTickProxy::~UiTickProxy()
{
    Stop();
    
    callback_ = nullptr;
}

//////////////////////////////////////////////////////

void UiTickProxy::Start(int intervalMs)
{
    if (!timer_.IsRunning())
    {
        Bind(wxEVT_TIMER, &UiTickProxy::OnTimer, this);
    }

    timer_.Start(intervalMs);
}

bool UiTickProxy::IsRunning() const
{
    return timer_.IsRunning();
}

void UiTickProxy::Stop()
{
    Unbind(wxEVT_TIMER, &UiTickProxy::OnTimer, this);

    timer_.Stop();
}

//////////////////////////////////////////////////////

void UiTickProxy::OnTimer(wxTimerEvent&)
{
    if (callback_)
        callback_();
}