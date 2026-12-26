#include "AmethystPCH.h"
#include "InputSystem.h"
#include "Events/GamepadEvents.h"
#include "Events/KeyboardEvents.h"
#include "Events/MouseEvents.h"

#include <SDL3/SDL.h>

#include <ranges>

void CInputSystem::Initialize(CEventBroadcaster& EventBroadcaster)
{
    FKeys::InitializeKeys();

    // Priority 0 puts this ahead of anything that wants to react to *processed* input state
    // rather than the raw event (gameplay action bindings, UI focus handling, etc.) -- see
    // CEventBroadcaster::AddListener's own doc comment on priority ordering.
    // This listener never marks events as handled, so it never blocks propagation to anything downstream.
    m_ListenerHandle = EventBroadcaster.AddListener([this](IEvent& Event) { OnEvent(Event); }, 0);
}

void CInputSystem::Shutdown(CEventBroadcaster& EventBroadcaster) const
{
    EventBroadcaster.RemoveListener(m_ListenerHandle);

    for (const CGamepadState& GamepadState : m_GamepadStates)
    {
        if (GamepadState.bConnected && GamepadState.Handle)
            SDL_CloseGamepad(GamepadState.Handle);
    }
}

// Called right before the game's tick. Events are pumped into the state by the event listener every loop iteration,
// so everything the game is about to see has already accumulated; the only thing left to sample is the gamepad axes.
void CInputSystem::BeginFrame()
{
    PollGamepads();
}

// Called right after the game's tick, once per tick (not once per loop iteration).
// Everything accumulated since the previous tick has now been consumed, so this is where one-tick states expire and per-tick accumulators reset.
void CInputSystem::EndFrame()
{
    m_MouseState.PreviousX = m_MouseState.CurrentX;
    m_MouseState.PreviousY = m_MouseState.CurrentY;
    m_MouseState.DeltaX = 0.0f;
    m_MouseState.DeltaY = 0.0f;
    m_MouseState.ScrollX = 0.0f;
    m_MouseState.ScrollY = 0.0f;

    m_TimestampedInputEvents.clear();

    TransitionPressedKeys();
    TransitionPressedMouseButtons();
    TransitionPressedGamepadButtons();

    ClearReleasedKeys();
    ClearReleasedGamepadButtons();
}

/*----------------*/
/* -- Keyboard -- */
/*----------------*/

bool CInputSystem::IsKeyDown(const FKey& Key) const
{
    const auto It = m_KeyData.find(Key.GetKeyCode());

    return It != m_KeyData.end() && It->second.CurrentKeyState == EKeyState::Pressed;
}

bool CInputSystem::IsKeyHeld(const FKey& Key) const
{
    const auto It = m_KeyData.find(Key.GetKeyCode());

    return It != m_KeyData.end() && (It->second.CurrentKeyState == EKeyState::Pressed || It->second.CurrentKeyState == EKeyState::Held);
}

bool CInputSystem::IsKeyUp(const FKey& Key) const
{
    const auto It = m_KeyData.find(Key.GetKeyCode());

    return It != m_KeyData.end() && It->second.CurrentKeyState == EKeyState::Released;
}

/*-------------*/
/* -- Mouse -- */
/*-------------*/

bool CInputSystem::IsMouseButtonDown(const FKey& MouseButton) const
{
    const auto It = m_MouseButtonData.find(MouseButton.GetKeyCode());

    return It != m_MouseButtonData.end() && It->second.CurrentState == EKeyState::Pressed;
}

bool CInputSystem::IsMouseButtonHeld(const FKey& MouseButton) const
{
    const auto It = m_MouseButtonData.find(MouseButton.GetKeyCode());

    return It != m_MouseButtonData.end() && (It->second.CurrentState == EKeyState::Pressed || It->second.CurrentState == EKeyState::Held);
}

bool CInputSystem::IsMouseButtonUp(const FKey& MouseButton) const
{
    const auto It = m_MouseButtonData.find(MouseButton.GetKeyCode());

    return It != m_MouseButtonData.end() && It->second.CurrentState == EKeyState::Released;
}

/*----------------*/
/* -- Gamepads -- */
/*----------------*/

std::string_view CInputSystem::GetGamepadName(int32 GamepadIndex) const
{
    if (!IsValidGamepadIndex(GamepadIndex))
        return "Invalid Gamepad";

    return m_GamepadStates[GamepadIndex].Name;
}

bool CInputSystem::IsGamepadButtonDown(int32 GamepadIndex, EGamepadButton Button) const
{
    if (!IsGamepadConnected(GamepadIndex))
        return false;

    return m_GamepadStates[GamepadIndex].GetButtonState(Button) == EKeyState::Pressed;
}

bool CInputSystem::IsGamepadButtonHeld(int32 GamepadIndex, EGamepadButton Button) const
{
    if (!IsGamepadConnected(GamepadIndex))
        return false;

    const EKeyState State = m_GamepadStates[GamepadIndex].GetButtonState(Button);
    return State == EKeyState::Pressed || State == EKeyState::Held;
}

bool CInputSystem::IsGamepadButtonUp(int32 GamepadIndex, EGamepadButton Button) const
{
    if (!IsGamepadConnected(GamepadIndex))
        return false;

    return m_GamepadStates[GamepadIndex].GetButtonState(Button) == EKeyState::Released;
}

float CInputSystem::GetGamepadAxis(int32 GamepadIndex, EGamepadAxis Axis, float DeadZone) const
{
    if (!IsGamepadConnected(GamepadIndex))
        return 0.0f;

    return ApplyDeadZone(m_GamepadStates[GamepadIndex].GetRawAxis(Axis), DeadZone);
}

/*-----------------------*/
/* -- Action Mappings -- */
/*-----------------------*/

bool CInputSystem::GetAction(const std::string& ActionName) const
{
    const auto Iterator = m_ActionBindings.find(ActionName);
    if (Iterator == m_ActionBindings.end())
        return false;

    for (const auto& [SourceType, Trigger, Key, GamepadIndex, GamepadButton] : Iterator->second)
    {
        bool bTriggered = false;

        if (SourceType == FInputActionBinding::EActionSourceType::Key)
        {
            switch (Trigger)
            {
                case EInputActionTrigger::Pressed:  bTriggered = IsKeyDown(Key) || IsMouseButtonDown(Key); break;
                case EInputActionTrigger::Released: bTriggered = IsKeyUp(Key) || IsMouseButtonUp(Key); break;
                case EInputActionTrigger::Held:     bTriggered = IsKeyHeld(Key) || IsMouseButtonHeld(Key); break;
            }
        }
        else
        {
            switch (Trigger)
            {
                case EInputActionTrigger::Pressed:  bTriggered = IsGamepadButtonDown(GamepadIndex, GamepadButton); break;
                case EInputActionTrigger::Released: bTriggered = IsGamepadButtonUp(GamepadIndex, GamepadButton); break;
                case EInputActionTrigger::Held:     bTriggered = IsGamepadButtonHeld(GamepadIndex, GamepadButton); break;
            }
        }

        if (bTriggered)
            return true;
    }

    return false;
}

/*---------------------*/
/* -- Axis Mappings -- */
/*---------------------*/

float CInputSystem::GetAxis(const std::string& AxisName) const
{
    const auto It = m_AxisBindings.find(AxisName);
    if (It == m_AxisBindings.end())
        return 0.0f;

    float Value = 0.0f;

    for (const auto& [SourceType, Key, Scale, GamepadIndex, GamepadAxis, AxisScale, DeadZone] : It->second)
    {
        if (SourceType == FInputAxisBinding::EActionSourceType::Key)
        {
            if (IsKeyHeld(Key))
                Value += Scale;
        }
        else
        {
            Value += GetGamepadAxis(GamepadIndex, GamepadAxis, DeadZone) * AxisScale;
        }
    }

    return Value;
}

/*--------------------------*/
/* -- Internal Functions -- */
/*--------------------------*/

void CInputSystem::OnEvent(IEvent& Event)
{
    CEventDispatcher Dispatcher(Event);
    Dispatcher.Dispatch<CKeyPressedEvent>([this](const CKeyPressedEvent& KeyPressedEvent)
    {
        UpdateKeyState(KeyPressedEvent.GetKey(), EKeyState::Pressed);

        if (!KeyPressedEvent.IsKeyHeldDown())
        {
            FTimestampedInputEvent TimestampedInputEvent;
            TimestampedInputEvent.SourceType = FTimestampedInputEvent::ESourceType::Key;
            TimestampedInputEvent.bPressed = true;
            TimestampedInputEvent.Key = KeyPressedEvent.GetKey();
            TimestampedInputEvent.TimestampNs = KeyPressedEvent.TimestampNs;

            m_TimestampedInputEvents.push_back(TimestampedInputEvent);
        }

        return false;
    });

    Dispatcher.Dispatch<CKeyReleasedEvent>([this](const CKeyReleasedEvent& KeyReleasedEvent)
    {
        UpdateKeyState(KeyReleasedEvent.GetKey(), EKeyState::Released);

        FTimestampedInputEvent TimestampedInputEvent;
        TimestampedInputEvent.SourceType = FTimestampedInputEvent::ESourceType::Key;
        TimestampedInputEvent.bPressed = false;
        TimestampedInputEvent.Key = KeyReleasedEvent.GetKey();
        TimestampedInputEvent.TimestampNs = KeyReleasedEvent.TimestampNs;

        m_TimestampedInputEvents.push_back(TimestampedInputEvent);

        return false;
    });

    Dispatcher.Dispatch<CMouseButtonPressedEvent>([this](const CMouseButtonPressedEvent& MouseButtonPressedEvent)
    {
        UpdateMouseButtonState(MouseButtonPressedEvent.GetMouseButton(), EKeyState::Pressed);

        return false;
    });

    Dispatcher.Dispatch<CMouseButtonReleasedEvent>([this](const CMouseButtonReleasedEvent& MouseButtonReleasedEvent)
    {
        UpdateMouseButtonState(MouseButtonReleasedEvent.GetMouseButton(), EKeyState::Released);

        return false;
    });

    Dispatcher.Dispatch<CMouseMovedEvent>([this](const CMouseMovedEvent& MouseMovedEvent)
    {
        m_MouseState.DeltaX += MouseMovedEvent.GetXPosition() - m_MouseState.CurrentX;
        m_MouseState.DeltaY += MouseMovedEvent.GetYPosition() - m_MouseState.CurrentY;
        m_MouseState.CurrentX = MouseMovedEvent.GetXPosition();
        m_MouseState.CurrentY = MouseMovedEvent.GetYPosition();

        return false;
    });

    Dispatcher.Dispatch<CMouseScrolledEvent>([this](const CMouseScrolledEvent& MouseScrolledEvent)
    {
        m_MouseState.ScrollX += MouseScrolledEvent.GetXOffset();
        m_MouseState.ScrollY += MouseScrolledEvent.GetYOffset();

        return false;
    });

    Dispatcher.Dispatch<CGamepadConnectedEvent>([this](const CGamepadConnectedEvent& GamepadConnectedEvent)
    {
        OnGamepadConnected(GamepadConnectedEvent.GetGamepadID());

        return false;
    });

    Dispatcher.Dispatch<CGamepadDisconnectedEvent>([this](const CGamepadDisconnectedEvent& GamepadDisconnectedEvent)
    {
        OnGamepadDisconnected(GamepadDisconnectedEvent.GetGamepadID());

        return false;
    });

    Dispatcher.Dispatch<CGamepadButtonPressedEvent>([this](const CGamepadButtonPressedEvent& GamepadButtonPressedEvent)
    {
        OnGamepadButtonChanged(GamepadButtonPressedEvent.GetGamepadID(), GamepadButtonPressedEvent.GetButton(), true, GamepadButtonPressedEvent.TimestampNs);

        return false;
    });

    Dispatcher.Dispatch<CGamepadButtonReleasedEvent>([this](const CGamepadButtonReleasedEvent& GamepadButtonReleasedEvent)
    {
        OnGamepadButtonChanged(GamepadButtonReleasedEvent.GetGamepadID(), GamepadButtonReleasedEvent.GetButton(), false, GamepadButtonReleasedEvent.TimestampNs);

        return false;
    });
}

void CInputSystem::UpdateKeyState(const FKey& KeyToUpdate, EKeyState NewState)
{
    if (!KeyToUpdate.IsValid())
        return;

    auto& [Key, CurrentKeyState, OldKeyState] = m_KeyData[KeyToUpdate.GetKeyCode()];
    Key = KeyToUpdate;
    OldKeyState = CurrentKeyState;
    CurrentKeyState = NewState;
}

void CInputSystem::UpdateMouseButtonState(const FKey& MouseButtonToUpdate, EKeyState NewState)
{
    if (!MouseButtonToUpdate.IsValid())
        return;

    auto& [MouseButton, CurrentState, OldState] = m_MouseButtonData[MouseButtonToUpdate.GetKeyCode()];
    MouseButton = MouseButtonToUpdate;
    OldState = CurrentState;
    CurrentState = NewState;
}

void CInputSystem::OnGamepadConnected(uint32 GamepadID)
{
    for (int32 i = 0; i < GMaxGamepadCount; ++i)
    {
        if (!m_GamepadStates[i].bConnected)
        {
            SDL_Gamepad* GamepadHandle = SDL_OpenGamepad(GamepadID);
            if (!GamepadHandle)
            {
                ENGINE_LOG_WARN_TAG("Input", "Failed to open gamepad {}: {}", GamepadID, SDL_GetError());
                return;
            }

            m_GamepadStates[i].Handle = GamepadHandle;
            m_GamepadStates[i].bConnected = true;
            m_GamepadStates[i].Name = SDL_GetGamepadName(GamepadHandle) ? SDL_GetGamepadName(GamepadHandle) : "Unknown";

            ENGINE_LOG_INFO_TAG("Input", "Gamepad {} ('{}') connected.", i, m_GamepadStates[i].Name);
            return;
        }
    }

    ENGINE_LOG_WARN_TAG("Input", "Maximum gamepad count ({}) reached; ignoring new gamepad.", GMaxGamepadCount);
}

void CInputSystem::OnGamepadDisconnected(uint32 GamepadID)
{
    for (int32 i = 0; i < GMaxGamepadCount; ++i)
    {
        CGamepadState& GamepadState = m_GamepadStates[i];
        if (GamepadState.bConnected && GamepadState.Handle && SDL_GetJoystickID(SDL_GetGamepadJoystick(GamepadState.Handle)) == GamepadID)
        {
            ENGINE_LOG_INFO_TAG("Input", "Gamepad {} ('{}') disconnected.", i, GamepadState.Name);

            SDL_CloseGamepad(GamepadState.Handle);
            GamepadState = CGamepadState {};

            return;
        }
    }
}

void CInputSystem::OnGamepadButtonChanged(uint32 GamepadID, EGamepadButton Button, bool bPressed, uint64 TimestampNs)
{
    const int32 Slot = FindGamepadSlotByID(GamepadID);
    if (Slot == -1)
        return;

    EKeyState& ButtonState = m_GamepadStates[Slot].ButtonStates[static_cast<uint8>(Button)];
    ButtonState = bPressed ? EKeyState::Pressed : EKeyState::Released;

    FTimestampedInputEvent TimestampedInputEvent;
    TimestampedInputEvent.SourceType = FTimestampedInputEvent::ESourceType::GamepadButton;
    TimestampedInputEvent.bPressed = bPressed;
    TimestampedInputEvent.GamepadIndex = Slot;
    TimestampedInputEvent.GamepadButton = Button;
    TimestampedInputEvent.TimestampNs = TimestampNs;

    m_TimestampedInputEvents.push_back(TimestampedInputEvent);
}

int32 CInputSystem::FindGamepadSlotByID(uint32 GamepadID) const
{
    for (int32 i = 0; i < GMaxGamepadCount; ++i)
    {
        const CGamepadState& GamepadState = m_GamepadStates[i];
        if (GamepadState.bConnected && GamepadState.Handle && SDL_GetJoystickID(SDL_GetGamepadJoystick(GamepadState.Handle)) == GamepadID)
            return i;
    }

    return -1;
}

void CInputSystem::TransitionPressedKeys()
{
    for (auto& Data : m_KeyData | std::views::values)
    {
        if (Data.CurrentKeyState == EKeyState::Pressed)
            UpdateKeyState(Data.Key, EKeyState::Held);
    }
}

void CInputSystem::TransitionPressedMouseButtons()
{
    for (auto& Data : m_MouseButtonData | std::views::values)
    {
        if (Data.CurrentState == EKeyState::Pressed)
            UpdateMouseButtonState(Data.MouseButton, EKeyState::Held);
    }
}

void CInputSystem::TransitionPressedGamepadButtons()
{
    for (CGamepadState& GamepadState : m_GamepadStates)
    {
        if (!GamepadState.bConnected)
            continue;

        for (EKeyState& ButtonState : GamepadState.ButtonStates)
        {
            if (ButtonState == EKeyState::Pressed)
                ButtonState = EKeyState::Held;
        }
    }
}

void CInputSystem::ClearReleasedKeys()
{
    for (auto& Data : m_KeyData | std::views::values)
    {
        if (Data.CurrentKeyState == EKeyState::Released)
            UpdateKeyState(Data.Key, EKeyState::Unknown);
    }

    for (auto& Data : m_MouseButtonData | std::views::values)
    {
        if (Data.CurrentState == EKeyState::Released)
            UpdateMouseButtonState(Data.MouseButton, EKeyState::Unknown);
    }
}

void CInputSystem::ClearReleasedGamepadButtons()
{
    for (CGamepadState& GamepadState : m_GamepadStates)
    {
        if (!GamepadState.bConnected)
            continue;

        for (EKeyState& ButtonState : GamepadState.ButtonStates)
        {
            if (ButtonState == EKeyState::Released)
                ButtonState = EKeyState::Unknown;
        }
    }
}

void CInputSystem::PollGamepads()
{
    for (CGamepadState& GamepadState : m_GamepadStates)
    {
        if (!GamepadState.bConnected || !GamepadState.Handle)
            continue;

        for (uint8 AxisIndex = 0; AxisIndex < CGamepadState::AxisCount; ++AxisIndex)
        {
            const int16 RawValue = SDL_GetGamepadAxis(GamepadState.Handle, static_cast<SDL_GamepadAxis>(AxisIndex));

            const bool bIsTrigger = (AxisIndex == static_cast<uint8>(EGamepadAxis::LeftTrigger) || AxisIndex == static_cast<uint8>(EGamepadAxis::RightTrigger));

            GamepadState.RawAxisValues[AxisIndex] = bIsTrigger
                ? static_cast<float>(RawValue) / 32767.0f
                : static_cast<float>(RawValue) / (RawValue < 0 ? 32768.0f : 32767.0f);
        }
    }
}

float CInputSystem::ApplyDeadZone(float Value, float DeadZone)
{
    if (std::abs(Value) < DeadZone)
        return 0.0f;

    const float Sign = Value < 0.0f ? -1.0f : 1.0f;
    return Sign * ((std::abs(Value) - DeadZone) / (1.0f - DeadZone));
}
