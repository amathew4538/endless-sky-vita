/* sprite.frag
Copyright (c) 2014 by Michael Zahniser

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

precision mediump float;
uniform int useSwizzleMask;
uniform float frame;
uniform float frameCount;
uniform int uniqueSwizzleMaskFrames;
uniform vec2 blur;
uniform mat4 swizzleMatrix;
uniform int useSwizzle;
uniform float alpha;
const int range = 5;

#ifdef ES_VITA
uniform sampler2D tex;
uniform sampler2D swizzleMask;
vec4 sampleSprite(vec2 coord, float layer) {
	return texture2D(tex, vec2(coord.x, (coord.y + layer) / frameCount));
}
vec4 sampleSwizzleMask(vec2 coord, float layer) {
	float count = uniqueSwizzleMaskFrames > 0 ? frameCount : 1.0;
	return texture2D(swizzleMask, vec2(coord.x, (coord.y + layer) / count));
}
#else
precision mediump sampler2DArray;
uniform sampler2DArray tex;
uniform sampler2DArray swizzleMask;
vec4 sampleSprite(vec2 coord, float layer) {
	return texture(tex, vec3(coord, layer));
}
vec4 sampleSwizzleMask(vec2 coord, float layer) {
	return texture(swizzleMask, vec3(coord, layer));
}
#endif

in vec2 fragTexCoord;

out vec4 finalColor;

void main() {
	float first = floor(frame);
	float second = mod(ceil(frame), frameCount);
	float fade = frame - first;
	vec4 color;
	if(blur.x == 0.f && blur.y == 0.f)
	{
		if(fade != 0.f)
			color = mix(
				sampleSprite(fragTexCoord, first),
				sampleSprite(fragTexCoord, second), fade);
		else
			color = sampleSprite(fragTexCoord, first);
	}
	else
	{
		color = vec4(0., 0., 0., 0.);
		const float divisor = float(range * (range + 2) + 1);
		for(int i = -range; i <= range; ++i)
		{
			int absIndex = (i < 0) ? -i : i;
			float sampleWeight = float(range + 1 - absIndex) / divisor;
			vec2 coord = fragTexCoord + (blur * float(i)) / float(range);
			if(fade != 0.f)
				color += sampleWeight * mix(
					sampleSprite(coord, first),
					sampleSprite(coord, second), fade);
			else
				color += sampleWeight * sampleSprite(coord, first);
		}
	}
	if(useSwizzle > 0)
	{
		vec4 swizzleColor;
		swizzleColor = color * swizzleMatrix;
		if(useSwizzleMask > 0)
		{
			float swizzleMaskFrame = 0.f;
			if(uniqueSwizzleMaskFrames > 0)
			{
				swizzleMaskFrame = first;
			}
			float factor = sampleSwizzleMask(fragTexCoord, swizzleMaskFrame).r;
			color = color * factor + swizzleColor * (1.0 - factor);
		}
		else
			color = swizzleColor;
	}
	finalColor = color * alpha;
}
