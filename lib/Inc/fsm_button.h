/**
 * @file fsm_button.h
 * @brief Header for fsm_button.c file.
 * @author Teacher from the Departamento de Ingeniería Electrónica. Original author: Pedro J. Malagón.
 * @date 2026-10-28
 */

#ifndef FSM_BUTTON_H_
#define FSM_BUTTON_H_

/* Includes ------------------------------------------------------------------*/
/* Standard C includes */
#include <stdbool.h>
#include <stdint.h>

/* FSM include */
#include "fsm.h"

/* Typedefs --------------------------------------------------------------------*/

/**
 * @brief Make `fsm_button_t` struct public 
 */
typedef struct fsm_button_t fsm_button_t;

/**
 * @brief Alias to refer to a pointer to a pressed change callback function.
 */
typedef void (*fsm_button_change_cb_t)(fsm_button_t* p_fsm);

/**
 * @brief Structure button state machine state and configuration.
 */
struct fsm_button_t
{
  fsm_t f; /*!< FSM struct */
  uint32_t button_id;
  uint32_t debounce_time;
  uint32_t last_change;
  uint32_t now;
  uint32_t pressed_id;
  uint32_t duration;
  bool pressed;
  fsm_button_change_cb_t change_cb;
};

/* Function prototypes -----------------------------------------------------------------*/

/**
 * @brief Allocates memory and create a new button state machine from a configuration data.
 *
 * Allocates memory and initiates internal values of the button pressed state machine. The pressed_id is set to 0
 * and it checks the status of the button to set the initial state of the button pressed state machine.
 *
 * @param debounce_time Debounce time (in any time unit) of the button
 * @param button_id Id of the button for the external function
 * @return fsm_button_t* Pointer to the memory address where the new button state machine is located
 */
fsm_button_t *fsm_button_new(uint32_t debounce_time, uint32_t button_id);

/**
 * @brief It frees the memory previously allocated for the state machine. Once this function is called, the state machine becomes unusable. It is only necessary to call this function if the state machine was previously created by calling the `fsm_button_new` function.
 *
 * @param p_fsm Pointer to the memory address where the new state machine is located
 */
void fsm_button_destroy(fsm_button_t *p_fsm);

/**
 * @brief Configure button pressed state machine
 *
 * Initiates internal values of the button pressed state machine. The pressed_id is set to 0
 * and it checks the status of the button to set the initial state of the button pressed state machine.
 *
 * @param p_fsm Pointer to the memory address where the state machine is located
 * @param debounce_time Debounce time (in any time unit) of the button
 * @param button_id Id of the button for the external function
 */
void fsm_button_init(fsm_button_t *p_fsm, uint32_t debounce_time, uint32_t button_id);

/**
 * @brief Get the button id
 *
 * @param p_fsm Pointer to the memory address where the state machine is located
 * @return int Button id
 */
uint32_t fsm_button_get_button_id(fsm_button_t *p_fsm);

/**
 * @brief Get the debounce time
 *
 * @param p_fsm Pointer to the memory address where the state machine is located
 * @return int Debounce time
 */
uint32_t fsm_button_get_debounce_time(fsm_button_t *p_fsm);

/**
 * @brief Get button pressed data
 *
 * @param p_fsm Pointer to the memory address where the state machine is located
 * @param p_pressed_id Pointer to the memory where last pressed_id is stored. pressed_id is incremented for each button pressed.
 * @param p_duration Pointer to the memory where current or last duration of button pressed is stored.
 * @return bool Indicates if the button is still pressed
 */
bool fsm_button_get_pressed_data(fsm_button_t *p_fsm, uint32_t* p_pressed_id, uint32_t* p_duration);

/**
 * @brief Set button pressed callback
 *
 * @param p_fsm Pointer to the memory address where the state machine is located
 * @param button_change_cb Function pointer to button_change_cb.
 */
void fsm_button_set_change_cb(fsm_button_t *p_fsm, fsm_button_change_cb_t cb);

/**
 * \section Low-level functions of fsm_button
 * 
 *  These functions are used by fsm_button to access low level details
 *  required to complete its functionality: get the current time, check if the button is pressed,
 *  clear the interrupt flag and check if the interrupt flag is set.
 * 
 *  They must be implemented by the user of fsm_button, as they depend on specific low level firmware.
 **/

/**
 * @brief Get the current time in any time unit
 *
 * @return uint32_t Current time
 */
uint32_t fsm_button_ll_get_time();

/**
 * @brief Check if a button is pressed
 *
 * @param button_id Id of the button to check
 * @return bool Indicates if the button is pressed
 */
bool fsm_button_ll_is_pressed(uint32_t button_id);

/**
 * @brief Clear the interrupt flag of a button
 *
 * @param button_id Id of the button to check
 */
void fsm_button_ll_clear_flag(uint32_t button_id);

/**
 * @brief Check if a button interrupt flag is set
 *
 * @param button_id Id of the button to check
 * @return bool Indicates if the button flag is set
 */
bool fsm_button_ll_is_flag(uint32_t button_id);

#endif /* FSM_BUTTON_H_ */
