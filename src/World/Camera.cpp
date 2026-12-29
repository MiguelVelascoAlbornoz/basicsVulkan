#include "Camera.h"
#include <cmath>
#include <stdexcept>


static float normalizeAngle(float angle)
{
	return std::fmod(angle, 360.0f);   // en normalizeAngle

}
 /**
  * @brief updated de rotationMatrix and consequently all the dependent matrix and vector of the rotationMatrix (viewMatrix, viewProjectionMatrix, front, right and up vectors)
  * @details 
  * This function normalize each angle in a [-180;180] range except of the pitch.
  * The pitch is clamped to the range [-89;89].
  * The yawToRoll is used to set the angle (in Up axis) of rotation in which the roll is applied. Ex 0rad meeans that roll is alined with the plane perpendicular to front vector.
  * The direction vector are calculated by multiplying the rotationMatrix with the default direction vectors.
  * The rotationMatrix is calculated by multiplying the rotation matrices of each angle in the order: pitch * yaw * yawToRoll * roll * -yawToRoll.
  */
 void Camera::setRotation(float yaw, float pitch, float roll) {
	 yaw = normalizeAngle(yaw);
	 roll = normalizeAngle(roll);
	  pitch = std::fmod(pitch, 180.0f);  // en setRotation
	 this->pitch = pitch;
	 this->yaw = yaw;
	 this->roll = roll;
	 const float rPitch = glm::radians(pitch);
	 const float rYaw = glm::radians(yaw);
	 const float rRoll = glm::radians(roll);
	 rotationMatrix =  glm::rotate(glm::mat4(1.0f), rPitch, glm::vec3(1.0f, 0.0f, 0.0f))* glm::rotate(glm::mat4(1.0f), rYaw, glm::vec3(0.0f, 1.0f, 0.0f)) * glm::rotate(glm::mat4(1.0f), rRoll, glm::vec3(0.0f, 0.0f, 1.0f)) ;
	 
     front = vec3(vec4(vec3(1.0f,0.0f,0.0f),1.0f) * rotationMatrix);
     up = vec3(vec4(vec3(0.0f,1.0f,0.0f),1.0f) * rotationMatrix);
     updateViewMatrix();
	 updateViewProjectionMatrix();
	
 }
 /**
  * @brief Updates the view matrix and consequently the matrix dependent on this.
  * @details The view matrix is calculated using the glm::lookAt function, which creates a view matrix based on the camera's position, the target point (position + front), and the up vector.
  */
void Camera::updateViewMatrix() {
	  viewMatrix = lookAt(position,position+front,up);
 }

 /**
  * @brief Sets the perspective projection parameters and updates the projection matrix and the view-projection matrix.
  * @details The projection matrix is calculated using the glm::perspective function, which creates a perspectiveProjectio.
  */
void Camera::setPerspective(float fov, float aspectRatio, float nearPlane, float farPlane) {
	if (fov <= 0 || fov >= 180) throw std::invalid_argument("Invalid fov");
	if (aspectRatio <= 0 || aspectRatio >= 1) throw std::invalid_argument("Invalid aspectRatio");
	if (nearPlane <= 0 || nearPlane >= farPlane) throw std::invalid_argument("Invalid nearPlane");
	if (farPlane <= nearPlane) throw std::invalid_argument("Invalid nearPlane");
    this->fov = fov;
    this->aspectRatio = aspectRatio;
    this->nearPlane = nearPlane;
    this->farPlane = farPlane;
    projectionMatrix = perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);
	projectionMatrix[1][1] *=-1;
    updateViewProjectionMatrix();

}
/**
 * @brief Sets the orthogonal projection parameters and updates the projection matrix and the view-projection matrix.
 * @details The projection matrix is calculated using the glm::ortho function, which creates an orthographic projection matrix based on the specified left, right, bottom, top, near, and far clipping planes.
 */
void Camera::setOrtho(float left, float right, float up, float down, float mfar, float mnear) {
	//if (left < 0 || right < 0 || up < 0 || down < 0) throw std::invalid_argument("Invalid left/right parameter");
	if (mfar <= mnear) throw std::invalid_argument("Invalid mnear parameter");
	if (mnear <= 0) throw std::invalid_argument("Invalid mnear parameter");
	projectionMatrix = glm::ortho(left,right,down,up,mnear,mfar);
	updateViewProjectionMatrix();

}
