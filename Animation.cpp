#include "stdafx.h"
#include "Animation.h"
#include <algorithm>
#include <cmath>

Animation::Animation()
{
}

Animation::~Animation()
{
}

void Animation::UpdateAnimation(float t)
{
	if (_playState == PLAY_STATE::PLAY && _lastTime > 0.f)
	{
		_playTime += _tickPerSecond * t;

		if (_playTime >= _lastTime)
		{
			if (_isRepeat)
			{
				_playTime = fmodf(_playTime, _lastTime);
			}
			else
			{
				_playTime = _lastTime;
				_playState = PLAY_STATE::STOP;
			}
		}
	}

	const XMVECTOR Z = XMVectorSet(0.f, 0.f, 0.f, 1.f);

	for (auto& node : _aniNode)
	{
		if (node.keyFrame.empty())
			continue;

		if (node.keyFrame.front().timePos >= _playTime || node.keyFrame.size() == 1)
		{
			XMVECTOR T = XMLoadFloat3(&node.keyFrame.front().trans);
			XMVECTOR S = XMLoadFloat3(&node.keyFrame.front().scale);
			XMVECTOR R = XMLoadFloat4(&node.keyFrame.front().rotation);

			XMStoreFloat4x4(&node.aniTM, XMMatrixAffineTransformation(S, Z, R, T));
		}
		else if (node.keyFrame.back().timePos <= _playTime)
		{
			XMVECTOR T = XMLoadFloat3(&node.keyFrame.back().trans);
			XMVECTOR S = XMLoadFloat3(&node.keyFrame.back().scale);
			XMVECTOR R = XMLoadFloat4(&node.keyFrame.back().rotation);

			XMStoreFloat4x4(&node.aniTM, XMMatrixAffineTransformation(S, Z, R, T));
		}
		else
		{
			const auto& key = node.keyFrame;
			for (size_t i = 0; i + 1 < key.size(); ++i)
			{
				if (_playTime >= key[i].timePos && _playTime <= key[i + 1].timePos)
				{
					float span = key[i + 1].timePos - key[i].timePos;
					float lerpRate = (span > 0.00001f) ? (_playTime - key[i].timePos) / span : 0.0f;

					XMVECTOR s1 = XMLoadFloat3(&key[i].scale);
					XMVECTOR s2 = XMLoadFloat3(&key[i + 1].scale);

					XMVECTOR t1 = XMLoadFloat3(&key[i].trans);
					XMVECTOR t2 = XMLoadFloat3(&key[i + 1].trans);

					XMVECTOR r1 = XMLoadFloat4(&key[i].rotation);
					XMVECTOR r2 = XMLoadFloat4(&key[i + 1].rotation);

					XMVECTOR T = XMVectorLerp(t1, t2, lerpRate);
					XMVECTOR S = XMVectorLerp(s1, s2, lerpRate);
					XMVECTOR R = XMQuaternionSlerp(r1, r2, lerpRate);

					XMStoreFloat4x4(&node.aniTM, XMMatrixAffineTransformation(S, Z, R, T));
					break;
				}
			}
		}
	}
}

void Animation::SetRepeat(bool flag)
{
	_isRepeat = flag;
}

XMMATRIX Animation::GetAniTM(const std::wstring& nodeName, XMMATRIX& tm)
{
	auto res = std::find_if(_aniNode.begin(), _aniNode.end(),
		[&](const AniNode& aniNode) { return nodeName == aniNode.name; });

	if (res != _aniNode.end())
		tm = XMLoadFloat4x4(&res->aniTM);

	return tm;
}
