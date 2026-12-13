#pragma once
#include "Core.h"
#include "Math.h"

#include <string>
#include <vector>

#include <algorithm>

struct ANIMATED_VERTEX
{
    Vec3 pos;
    Vec3 normal;
    Vec4 tangent;
    float tu;
    float tv;
    unsigned int bonesIDs[4];

    float boneWeights[4];

};

struct Bone
{
    std::string name;
    Matrix offset;
    int parentIndex;
};



struct Skeleton
{
    std::vector<Bone> bones;
    Matrix globalInverse;
};

struct AnimationFrame
{
    std::vector<Vec3> positions;
    std::vector<Quaternion> rotations;
    std:: vector<Vec3> scales;
};


                

class AnimationSequence
{
public:
    


    std::vector<AnimationFrame> frames;
    float ticksPerSecond;
    Vec3 interpolate(Vec3 p1, Vec3 p2, float t)
    {
        return ((p1 * (1.0f - t)) + (p2 * t));
    }

    Quaternion interpolate(Quaternion q1, Quaternion q2, float t)
    {
        return Quaternion::slerp(q1, q2, t);
    }

    float duration()
    {
        return ((float)frames.size() / ticksPerSecond);
    }
    void calcFrame(float t, int& frame, float& interpolationFact)
    {
        interpolationFact = t * ticksPerSecond;
        frame = (int)floorf(interpolationFact);
        interpolationFact = interpolationFact - (float)frame;
        frame = min(frame, frames.size() - 1);

    }

    int nextFrame(int frame)
    {
        return min(frame + 1, frames.size() - 1);
    }

    Matrix interpolateBoneToGlobal(Matrix* matrices, int baseFrame, float interpolationFact,
        Skeleton* skeleton, int boneIndex)
    {
    

        Matrix scale = Matrix::Scaling(interpolate(frames[baseFrame].scales[boneIndex],
            frames[nextFrame(baseFrame)].scales[boneIndex], interpolationFact));

        Matrix rotation = interpolate(frames[baseFrame].rotations[boneIndex],
            frames[nextFrame(baseFrame)].rotations[boneIndex], interpolationFact).toMatrix();

        Matrix translation = Matrix::Translation(interpolate(frames[baseFrame].positions[boneIndex],
            frames[nextFrame(baseFrame)].positions[boneIndex], interpolationFact));

        Matrix local = translation * rotation * scale;

        if (skeleton->bones[boneIndex].parentIndex > -1)
        {
            Matrix global = matrices[skeleton->bones[boneIndex].parentIndex] * local;
            return global;
        }

          

        return local;
    }


};

class Animation
{
public:
    
    std::map<std::string, AnimationSequence> animations;
    Skeleton skeleton;


    int bonesSize() const
    {
        return (int)skeleton.bones.size();
    }

    void calcFrame(std::string name, float t, int& frame, float& interpolationFact)
    {
        animations[name].calcFrame(t, frame, interpolationFact);
    }

    Matrix interpolateBoneToGlobal(std::string name, Matrix* matrices, int baseFrame, float
        interpolationFact, int boneIndex) {
        return animations[name].interpolateBoneToGlobal(matrices, baseFrame,
            interpolationFact, &skeleton, boneIndex);
    }

    void calcFinalTransforms(Matrix* matrices)
    {
       

        for (int i = 0; i < bonesSize(); i++)
        {
            matrices[i] = matrices[i] *
                skeleton.bones[i].offset *
                skeleton.globalInverse;
        }

            
    }
   
};

class AnimationInstance
{
public:

    Animation* animation = nullptr;
    std::string currentAnimation;
    float t = 0.0f;

    std::vector<Matrix> matrices;

	void init(Animation* anim)
	{
		animation = anim;
		matrices.resize(256, Matrix::identity());
	}

    void resetAnimationTime()
    {
        t = 0;

    }

    bool animationFinished()
    {
        if (t > animation->animations[currentAnimation].duration())
        {
            return true;
        }
        return false;
    }

    void update(std::string name, float dt)
    {
        if (name == currentAnimation)
        {
            t += dt;
        }
        else
        {
            currentAnimation = name; t = 0;
        }

        if (animationFinished() == true) { resetAnimationTime(); }
        int frame = 0;
        float interpolationFact = 0;
        animation->calcFrame(name, t, frame, interpolationFact);
        for (int i = 0; i < animation->bonesSize(); i++)
        {
            matrices[i] = animation->interpolateBoneToGlobal(name, matrices.data(), frame, interpolationFact, i);
        }

        animation->calcFinalTransforms(matrices.data());
    }
};