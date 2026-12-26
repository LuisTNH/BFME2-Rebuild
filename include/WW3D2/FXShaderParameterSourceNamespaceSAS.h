// The standard effect parameter namespace (annotations and semantics): matrices, lights, shadows and the skeleton.
// Every matrix class has a three-slot table: ResolveBindings 0x0014FC48 is shared, and slot 2 writes the matrix that
// 0x0014D440, SetInverse 0x0014D474 and SetInverseTranspose 0x0014D4CB hand to the effect. Tables: SourceNamespace_Matrix
// 0x7D3828, Matrix_WorldToView 0x7D383C, Matrix_Projection 0x7D3848, Matrix_MeshToJointToWorld 0x7D3874.
#pragma once
#ifndef BFME2_FX_SHADER_PARAMETER_SOURCE_NAMESPACE_SAS_H
#define BFME2_FX_SHADER_PARAMETER_SOURCE_NAMESPACE_SAS_H

#include "WW3D2/FXShaderParameterSourceNamespace.h"

class Matrix4x4;

class FXShaderParameterSourceNamespaceSAS : public FXShaderParameterSourceNamespace
{
public:
	virtual void ResolveBindings(const char *name, const char *parameter, FXShaderParameterBinder *binder);

	class SourceNamespace_Matrix : public FXShaderParameterSourceNamespace
	{
	public:
		virtual void ResolveBindings(const char *name, const char *parameter, FXShaderParameterBinder *binder);
		virtual void slot02(Matrix4x4 &matrix) = 0;
	};

	class SourceNamespace_Camera : public FXShaderParameterSourceNamespace
	{
	public:
		class Matrix_WorldToView : public SourceNamespace_Matrix
		{
		public:
			virtual void slot02(Matrix4x4 &matrix);
		};

		class Matrix_Projection : public SourceNamespace_Matrix
		{
		public:
			virtual void slot02(Matrix4x4 &matrix);
		};

		virtual void ResolveBindings(const char *name, const char *parameter, FXShaderParameterBinder *binder);

	private:
		Matrix_WorldToView WorldToView;
		Matrix_Projection Projection;
	};

	// Only the matrix class is declared; the constructor 0x0014F40C shows three matrices and four more members.
	class SourceNamespace_Skeleton : public FXShaderParameterSourceNamespace
	{
	public:
		class Matrix_MeshToJointToWorld : public SourceNamespace_Matrix
		{
		public:
			virtual void slot02(Matrix4x4 &matrix);
		};

		virtual void ResolveBindings(const char *name, const char *parameter, FXShaderParameterBinder *binder);
	};
};

#endif
