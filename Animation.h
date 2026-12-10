//====================================================================================
//		## Animation ## (Animation data structures and playback class)
//====================================================================================
#pragma once

#include "stdafx.h"
#include <DirectXMath.h>
#include <vector>
#include <string>

using namespace DirectX;

enum class PLAY_STATE {
	PLAY, STOP
};

// KeyFrame info
struct KeyFrame {
	float		timePos		= 0.f;
	XMFLOAT3	trans		= XMFLOAT3(0.f, 0.f, 0.f);
	XMFLOAT4	rotation	= XMFLOAT4(0.f, 0.f, 0.f, 1.f);
	XMFLOAT3	scale		= XMFLOAT3(1.f, 1.f, 1.f);
};

// Animation channel node linked to a bone (uses XMFLOAT4X4 for safe vector alignment)
struct AniNode {
	std::vector<KeyFrame>	keyFrame;
	std::wstring			name	= L"none";

	XMFLOAT4X4				aniTM	= XMFLOAT4X4(
		1.f, 0.f, 0.f, 0.f,
		0.f, 1.f, 0.f, 0.f,
		0.f, 0.f, 1.f, 0.f,
		0.f, 0.f, 0.f, 1.f);
};

// Animation clip class
class Animation
{
public:
	Animation();
	~Animation();

	void				Play()										{	_playState	= PLAY_STATE::PLAY;	}
	void				Pause()										{	_playState	= PLAY_STATE::STOP;	}
	void				Stop()										{	_playState	= PLAY_STATE::STOP;
																		_playTime	= 0.f;				}

	bool				IsRepeat() const							{	return _isRepeat;				}
	bool				isPlaying() const							{	return _playState == PLAY_STATE::PLAY; }
	bool				isStop() const								{	return _playState == PLAY_STATE::STOP; }

	void				SetTickPerSecond(float tps)					{	_tickPerSecond = tps;			}
	void				SetDuration(float duration)					{	_duration = duration;			}
	void				SetLastFrame(float time)					{	_lastTime = time;				}
	void				SetName(const std::wstring& name)			{	_name = name;					}
	void				TurnRepeat()								{	_isRepeat = !_isRepeat;			}
	void				SetRepeat(bool flag);

	std::vector<AniNode>& GetAniNodeList()							{	return _aniNode;				}
	XMMATRIX			GetAniTM(const std::wstring& nodeName, XMMATRIX& tm);
	std::wstring		GetName() const								{	return _name;					}

	void				UpdateAnimation(float t);

private:
	std::vector<AniNode> _aniNode;

	std::wstring		_name			= L"none";
	float				_tickPerSecond	= 60.f;
	float				_duration		= 0.f;
	float				_playTime		= 0.f;
	float				_lastTime		= 0.f;

	bool				_isRepeat		= false;
	PLAY_STATE			_playState		= PLAY_STATE::STOP;
};
