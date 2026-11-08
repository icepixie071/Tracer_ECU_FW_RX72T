################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables
C_SRCS += \
../src/user/User_DRV8320H.c \
../src/user/User_MA730.c \
../src/user/User_MotorCtrl.c \
../src/user/User_RTT.c 

COMPILER_OBJS += \
src/user/User_DRV8320H.obj \
src/user/User_MA730.obj \
src/user/User_MotorCtrl.obj \
src/user/User_RTT.obj 

C_DEPS += \
src/user/User_DRV8320H.d \
src/user/User_MA730.d \
src/user/User_MotorCtrl.d \
src/user/User_RTT.d 

# Each subdirectory must supply rules for building sources it contributes
src/user/%.obj: ../src/user/%.c 
	@echo 'Scanning and building file: $<'
	ccrx -subcommand="src\user\cDepSubCommand.tmp" -output=dep="$(@:%.obj=%.d)" -MT="$(@:%.d=%.obj)" -MT="$(@:%.obj=%.d)" "$<"
	ccrx -subcommand="src\user\cSubCommand.tmp" "$<"


