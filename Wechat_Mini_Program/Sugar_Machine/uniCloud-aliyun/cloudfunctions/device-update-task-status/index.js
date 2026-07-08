'use strict'

const { handleHttpAction } = require('device-dispatch-core')

exports.main = async (event) => {
	return await handleHttpAction('updateTaskStatus', event)
}
