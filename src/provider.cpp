/***
 * Copyright 2026 HAProxy Technologies, Miroslav Zagorac <mzagorac@haproxy.com>
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "include.h"


#if OTELCPP_VERSION_GE(1, 28)
namespace otel_sdk_instrumentationscope = OPENTELEMETRY_NAMESPACE::sdk::instrumentationscope;

using otel_scope_configurator_trace = otel_sdk_instrumentationscope::ScopeConfigurator<otel_sdk_trace::TracerConfig>;
using otel_scope_configurator_logs  = otel_sdk_instrumentationscope::ScopeConfigurator<otel_sdk_logs::LoggerConfig>;
#endif


/***
 * NAME
 *   otel_tracer_provider_create - creates a new tracer provider
 *
 * SYNOPSIS
 *   int otel_tracer_provider_create(struct otelc_tracer *tracer, std::vector<std::unique_ptr<otel_sdk_trace::SpanProcessor>> &processors, std::unique_ptr<otel_sdk_trace::Sampler> &sampler, std::unique_ptr<otel_trace::TracerProvider> &provider)
 *
 * ARGUMENTS
 *   tracer     - tracer instance
 *   processors - the span processors to be used by the provider
 *   sampler    - the sampler to be used by the provider
 *   provider   - unique pointer to store the created tracer provider
 *
 * DESCRIPTION
 *   Creates a new tracer provider with the specified span processors and sampler.
 *   The provider is responsible for creating and managing tracer instances, and
 *   it is configured with resource attributes detected from the environment and
 *   the YAML configuration file.  The optional span_limits mapping of the
 *   provider entry supplies the per-span limits.
 *
 * RETURN VALUE
 *   Returns OTELC_RET_OK on success, or OTELC_RET_ERROR in case of an error.
 */
int otel_tracer_provider_create(struct otelc_tracer *tracer, std::vector<std::unique_ptr<otel_sdk_trace::SpanProcessor>> &processors, std::unique_ptr<otel_sdk_trace::Sampler> &sampler, std::unique_ptr<otel_trace::TracerProvider> &provider)
{
	otel_sdk_resource::Resource resource{};
	char                        path[OTEL_YAML_BUFSIZ];
	int64_t                     attribute_count = -1, attribute_value_length = -1, event_count = -1;
	int64_t                     link_count = -1, event_attribute_count = -1, link_attribute_count = -1;
	int                         rc;
#if OTELCPP_VERSION_GE(1, 28)
	std::unique_ptr<otel_sdk_trace::IdGenerator>   id_generator;
	std::unique_ptr<otel_scope_configurator_trace> tracer_configurator;
	otel_sdk_trace::SpanLimits                     span_limits = otel_sdk_trace::SpanLimits::NoLimits();
#endif

	OTELC_FUNC("%p, <processors>, <sampler>, <provider>", tracer);

	if (OTEL_NULL(tracer))
		OTELC_RETURN_INT(OTELC_RET_ERROR);

	OTEL_YAML_PATH(path, tracer, OTEL_YAML_PROVIDERS);
	if (otel_resource_create(tracer->ctx, "OpenTelemetry tracer provider", path, resource, &(tracer->err)) == OTELC_RET_ERROR)
		OTELC_RETURN_INT(OTELC_RET_ERROR);

	rc = yaml_get_node(tracer->ctx->fyd, &(tracer->err), 0, "OpenTelemetry span limits", path, nullptr,
	                   OTEL_YAML_ARG_INT64_SUB(0, PROVIDERS, span_limits, attribute_count, 0, OTEL_YAML_ARG_UINT32_MAX),
	                   OTEL_YAML_ARG_INT64_SUB(0, PROVIDERS, span_limits, attribute_value_length, 0, OTEL_YAML_ARG_UINT32_MAX),
	                   OTEL_YAML_ARG_INT64_SUB(0, PROVIDERS, span_limits, event_count, 0, OTEL_YAML_ARG_UINT32_MAX),
	                   OTEL_YAML_ARG_INT64_SUB(0, PROVIDERS, span_limits, link_count, 0, OTEL_YAML_ARG_UINT32_MAX),
	                   OTEL_YAML_ARG_INT64_SUB(0, PROVIDERS, span_limits, event_attribute_count, 0, OTEL_YAML_ARG_UINT32_MAX),
	                   OTEL_YAML_ARG_INT64_SUB(0, PROVIDERS, span_limits, link_attribute_count, 0, OTEL_YAML_ARG_UINT32_MAX),
	                   OTEL_YAML_END);
	if (rc == OTELC_RET_ERROR)
		OTELC_RETURN_INT(OTELC_RET_ERROR);

#if OTELCPP_VERSION_GE(1, 28)
	if (rc > 0) {
		/***
		 * A section that names at least one limit starts from the SDK
		 * defaults, and the keys not given keep their default.
		 */
		span_limits = otel_sdk_trace::SpanLimits{};

		if (attribute_count >= 0)
			span_limits.attribute_count_limit = OTEL_CAST_STATIC(uint32_t, attribute_count);
		if (attribute_value_length >= 0)
			span_limits.attribute_value_length_limit = OTEL_CAST_STATIC(size_t, attribute_value_length);
		if (event_count >= 0)
			span_limits.event_count_limit = OTEL_CAST_STATIC(uint32_t, event_count);
		if (link_count >= 0)
			span_limits.link_count_limit = OTEL_CAST_STATIC(uint32_t, link_count);
		if (event_attribute_count >= 0)
			span_limits.event_attribute_count_limit = OTEL_CAST_STATIC(uint32_t, event_attribute_count);
		if (link_attribute_count >= 0)
			span_limits.link_attribute_count_limit = OTEL_CAST_STATIC(uint32_t, link_attribute_count);
	}

	id_generator = otel::make_unique_nothrow<otel_sdk_trace::RandomIdGenerator>();
	if (OTEL_NULL(id_generator))
		OTEL_TRACER_RETURN_INT(OTEL_ERROR_MSG_ENOMEM("span id generator"));

	tracer_configurator = otel::make_unique_nothrow<otel_scope_configurator_trace>(otel_scope_configurator_trace::Builder(otel_sdk_trace::TracerConfig::Default()).Build());
	if (OTEL_NULL(tracer_configurator))
		OTEL_TRACER_RETURN_INT(OTEL_ERROR_MSG_ENOMEM("tracer configurator"));
#else
	if (rc > 0)
		OTEL_TRACER_RETURN_INT("Span limits are not supported by this OpenTelemetry library version");
#endif /* OTELCPP_VERSION_GE(1, 28) */

#ifdef OTELC_USE_MULTIPLE_PROCESSORS
#  if OTELCPP_VERSION_GE(1, 28)
	auto context_maybe = otel::make_unique_nothrow<otel_sdk_trace::TracerContext>(std::move(processors), std::move(resource), std::move(sampler), std::move(id_generator), std::move(tracer_configurator), span_limits);
#  else
	auto context_maybe = otel::make_unique_nothrow<otel_sdk_trace::TracerContext>(std::move(processors), std::move(resource), std::move(sampler));
#  endif
	if (OTEL_NULL(context_maybe))
		OTEL_TRACER_RETURN_INT("Unable to create OpenTelemetry tracer context");
	auto provider_maybe = otel_nostd::unique_ptr<otel_trace::TracerProvider>(otel::make_unique_nothrow<otel_sdk_trace::TracerProvider>(std::move(context_maybe)).release());
#else
	/* This build hands exactly one processor to the provider. */
	if (processors.empty())
		OTEL_TRACER_RETURN_INT("No OpenTelemetry trace processors configured");

#  if OTELCPP_VERSION_GE(1, 28)
	auto provider_maybe = otel_nostd::unique_ptr<otel_trace::TracerProvider>(otel::make_unique_nothrow<otel_sdk_trace::TracerProvider>(std::move(processors[0]), std::move(resource), std::move(sampler), std::move(id_generator), std::move(tracer_configurator), span_limits).release());
#  else
	auto provider_maybe = otel_nostd::unique_ptr<otel_trace::TracerProvider>(otel::make_unique_nothrow<otel_sdk_trace::TracerProvider>(std::move(processors[0]), std::move(resource), std::move(sampler)).release());
#  endif
#endif /* OTELC_USE_MULTIPLE_PROCESSORS */

	if (OTEL_NULL(provider_maybe))
		OTEL_TRACER_RETURN_INT("Unable to create OpenTelemetry tracer provider");

	provider = std::move(provider_maybe);

	OTELC_RETURN_INT(OTELC_RET_OK);
}


/***
 * NAME
 *   otel_tracer_provider_get - retrieves the per-instance tracer provider
 *
 * SYNOPSIS
 *   int otel_tracer_provider_get(struct otelc_tracer *tracer, otel_nostd::shared_ptr<otel_trace::TracerProvider> &provider)
 *
 * ARGUMENTS
 *   tracer   - tracer instance
 *   provider - shared pointer to store the per-instance tracer provider
 *
 * DESCRIPTION
 *   Retrieves the tracer provider that was constructed for this tracer instance
 *   at start time.  Multiple tracer instances may coexist within a single
 *   process, each with its own provider.
 *
 * RETURN VALUE
 *   Returns OTELC_RET_OK on success, or OTELC_RET_ERROR in case of an error.
 */
int otel_tracer_provider_get(struct otelc_tracer *tracer, otel_nostd::shared_ptr<otel_trace::TracerProvider> &provider)
{
	OTELC_FUNC("%p, <provider>", tracer);

	if (OTEL_NULL(tracer))
		OTELC_RETURN_INT(OTELC_RET_ERROR);

	auto *impl = OTEL_CAST_STATIC(struct otel_tracer_impl *, tracer->impl);
	if (OTEL_NULL(impl) || OTEL_NULL(impl->provider))
		OTEL_TRACER_RETURN_INT("Unable to get OpenTelemetry tracer provider");

	provider = impl->provider;

	OTELC_RETURN_INT(OTELC_RET_OK);
}


/***
 * NAME
 *   otel_meter_reader_create - creates a new periodic exporting metric reader
 *
 * SYNOPSIS
 *   int otel_meter_reader_create(struct otelc_meter *meter, std::unique_ptr<otel_sdk_metrics::PushMetricExporter> &exporter, std::unique_ptr<otel_sdk_metrics::PeriodicExportingMetricReader> &reader, const char *name)
 *
 * ARGUMENTS
 *   meter    - meter instance
 *   exporter - the metric exporter to be used by the reader
 *   reader   - unique pointer to store the created metric reader
 *   name     - name of the reader configuration node, or nullptr for default
 *
 * DESCRIPTION
 *   Creates a new periodic exporting metric reader with the specified exporter.
 *   The reader is responsible for collecting and exporting metrics at regular
 *   intervals, which are configured via the YAML file.
 *
 * RETURN VALUE
 *   Returns OTELC_RET_OK on success, or OTELC_RET_ERROR in case of an error.
 */
int otel_meter_reader_create(struct otelc_meter *meter, std::unique_ptr<otel_sdk_metrics::PushMetricExporter> &exporter, std::unique_ptr<otel_sdk_metrics::PeriodicExportingMetricReader> &reader, const char *name)
{
	/***
	 * The default values of export_interval and export_timeout are defined
	 * in the include file
	 * <opentelemetry/sdk/metrics/export/periodic_exporting_metric_reader_options.h>
	 */
	otel_sdk_metrics::PeriodicExportingMetricReaderOptions        options{};
	otel_sdk_metrics::PeriodicExportingMetricReaderRuntimeOptions rt_options{};
	char                                                          thread_name[OTEL_YAML_BUFSIZ] = "";
	char                                                          path[OTEL_YAML_BUFSIZ];
	int64_t                                                       export_interval = 60000, export_timeout = 30000;
	int64_t                                                       cpu_id = -1;
	int                                                           rc;

	OTELC_FUNC("%p, <exporter>, <reader>", meter);

	if (OTEL_NULL(meter))
		OTELC_RETURN_INT(OTELC_RET_ERROR);

	OTEL_YAML_PATH(path, meter, OTEL_YAML_READERS);
	rc = yaml_get_node(meter->ctx->fyd, &(meter->err), 0, "OpenTelemetry meter reader", path, name,
	                   OTEL_YAML_ARG_STR(0, READERS, thread_name),
	                   OTEL_YAML_ARG_INT64(0, READERS, cpu_id, -1, OTEL_MAX_CPU_ID),
	                   OTEL_YAML_ARG_INT64(0, READERS, export_interval, 100, 3600000),
	                   OTEL_YAML_ARG_INT64(0, READERS, export_timeout, 100, 3600000),
	                   OTEL_YAML_END);
	if (rc == OTELC_RET_ERROR)
		OTELC_RETURN_INT(OTELC_RET_ERROR);

	if (export_interval <= export_timeout)
		OTEL_METER_RETURN_INT("Periodic Exporting Metric Reader: invalid configuration: export_timeout must be less than export_interval");

	options.export_interval_millis = std::chrono::milliseconds(export_interval);
	options.export_timeout_millis  = std::chrono::milliseconds(export_timeout);

	if (*thread_name != '\0') {
		const auto thread_instrumentation = otel::make_shared_nothrow<otel_thread_instrumentation>(thread_name, OTEL_CAST_STATIC(int, cpu_id));
		if (!OTEL_NULL(thread_instrumentation))
			rt_options.periodic_thread_instrumentation = thread_instrumentation;
	}

	/*
	 * Wrap the exporter so that the periodic reader's export outcomes are
	 * counted and exposed through otelc_pipeline_status_get().  A metric reader
	 * has no queue, so there is nothing to count on the way in.
	 */
	auto counting_exporter = otel::make_unique_nothrow<otel_counting_metric_exporter>(std::move(exporter));
	if (OTEL_NULL(counting_exporter))
		OTEL_METER_RETURN_INT("Unable to create counting metric exporter");

	auto reader_maybe = otel::make_unique_nothrow<otel_sdk_metrics::PeriodicExportingMetricReader>(std::move(counting_exporter), options, rt_options);
	if (OTEL_NULL(reader_maybe))
		OTEL_METER_RETURN_INT("Unable to create Periodic Exporting Metric Reader");

	reader = std::move(reader_maybe);

	OTELC_RETURN_INT(OTELC_RET_OK);
}


/***
 * NAME
 *   otel_meter_provider_create - creates a new meter provider
 *
 * SYNOPSIS
 *   int otel_meter_provider_create(struct otelc_meter *meter, std::vector<std::unique_ptr<otel_sdk_metrics::PeriodicExportingMetricReader>> &readers, std::shared_ptr<otel_metrics::MeterProvider> &provider)
 *
 * ARGUMENTS
 *   meter    - meter instance
 *   readers  - vector of metric readers to attach to the provider
 *   provider - shared pointer to store the created meter provider
 *
 * DESCRIPTION
 *   Creates a new meter provider and attaches one or more metric readers.
 *   The provider is responsible for creating and managing meter instances, and
 *   it is configured with resource attributes detected from the environment and
 *   the YAML configuration file.
 *
 * RETURN VALUE
 *   Returns OTELC_RET_OK on success, or OTELC_RET_ERROR in case of an error.
 */
int otel_meter_provider_create(struct otelc_meter *meter, std::vector<std::unique_ptr<otel_sdk_metrics::PeriodicExportingMetricReader>> &readers, std::shared_ptr<otel_metrics::MeterProvider> &provider)
{
	otel_sdk_resource::Resource resource{};
	char                        path[OTEL_YAML_BUFSIZ];

	OTELC_FUNC("%p, <readers:%zu>, <provider>", meter, readers.size());

	if (OTEL_NULL(meter))
		OTELC_RETURN_INT(OTELC_RET_ERROR);

	OTEL_YAML_PATH(path, meter, OTEL_YAML_PROVIDERS);
	if (otel_resource_create(meter->ctx, "OpenTelemetry meter provider", path, resource, &(meter->err)) == OTELC_RET_ERROR)
		OTELC_RETURN_INT(OTELC_RET_ERROR);

	auto views_maybe = otel::make_unique_nothrow<otel_sdk_metrics::ViewRegistry>();
	if (OTEL_NULL(views_maybe))
		OTEL_METER_RETURN_INT("Unable to create OpenTelemetry meter views");
	auto provider_maybe = otel::make_shared_nothrow<otel_sdk_metrics::MeterProvider>(std::move(views_maybe), std::move(resource));
	if (OTEL_NULL(provider_maybe))
		OTEL_METER_RETURN_INT("Unable to create OpenTelemetry meter provider");

	const auto provider_sdk = OTEL_CAST_STATIC_PTR(otel_sdk_metrics::MeterProvider, provider_maybe);

	for (auto &reader : readers)
		provider_sdk->AddMetricReader(std::move(reader));

	provider = std::move(provider_maybe);

	OTELC_RETURN_INT(OTELC_RET_OK);
}


/***
 * NAME
 *   otel_logger_provider_create - creates a new logger provider
 *
 * SYNOPSIS
 *   int otel_logger_provider_create(struct otelc_logger *logger, std::vector<std::unique_ptr<otel_sdk_logs::LogRecordProcessor>> &processors, std::shared_ptr<otel_logs::LoggerProvider> &provider)
 *
 * ARGUMENTS
 *   logger     - logger instance
 *   processors - the log record processors to be used by the provider
 *   provider   - shared pointer to store the created logger provider
 *
 * DESCRIPTION
 *   Creates a new logger provider with the specified log record processors.
 *   The provider is responsible for creating and managing logger instances,
 *   and it is configured with resource attributes detected from the environment
 *   and the YAML configuration file.  The optional log_record_limits mapping of
 *   the provider entry supplies the per-record limits.
 *
 * RETURN VALUE
 *   Returns OTELC_RET_OK on success, or OTELC_RET_ERROR in case of an error.
 */
int otel_logger_provider_create(struct otelc_logger *logger, std::vector<std::unique_ptr<otel_sdk_logs::LogRecordProcessor>> &processors, std::shared_ptr<otel_logs::LoggerProvider> &provider)
{
	otel_sdk_resource::Resource resource{};
	char                        path[OTEL_YAML_BUFSIZ];
	int64_t                     attribute_count = -1, attribute_value_length = -1;
	int                         rc;
#if OTELCPP_VERSION_GE(1, 28)
	std::unique_ptr<otel_scope_configurator_logs> logger_configurator;
	otel_sdk_logs::LogRecordLimits                log_record_limits{};
#endif

	OTELC_FUNC("%p, <processors>, <provider>", logger);

	if (OTEL_NULL(logger))
		OTELC_RETURN_INT(OTELC_RET_ERROR);

	OTEL_YAML_PATH(path, logger, OTEL_YAML_PROVIDERS);
	if (otel_resource_create(logger->ctx, "OpenTelemetry logger provider", path, resource, &(logger->err)) == OTELC_RET_ERROR)
		OTELC_RETURN_INT(OTELC_RET_ERROR);

	rc = yaml_get_node(logger->ctx->fyd, &(logger->err), 0, "OpenTelemetry log record limits", path, nullptr,
	                   OTEL_YAML_ARG_INT64_SUB(0, PROVIDERS, log_record_limits, attribute_count, 0, OTEL_YAML_ARG_UINT32_MAX),
	                   OTEL_YAML_ARG_INT64_SUB(0, PROVIDERS, log_record_limits, attribute_value_length, 0, OTEL_YAML_ARG_UINT32_MAX),
	                   OTEL_YAML_END);
	if (rc == OTELC_RET_ERROR)
		OTELC_RETURN_INT(OTELC_RET_ERROR);

	if (processors.empty())
		OTEL_LOGGER_RETURN_INT("No OpenTelemetry logs processors configured");

#if OTELCPP_VERSION_GE(1, 28)
	if (attribute_count >= 0)
		log_record_limits.attribute_count_limit = OTEL_CAST_STATIC(size_t, attribute_count);
	if (attribute_value_length >= 0)
		log_record_limits.attribute_value_length_limit = OTEL_CAST_STATIC(size_t, attribute_value_length);

	logger_configurator = otel::make_unique_nothrow<otel_scope_configurator_logs>(otel_scope_configurator_logs::Builder(otel_sdk_logs::LoggerConfig::Default()).Build());
	if (OTEL_NULL(logger_configurator))
		OTEL_LOGGER_RETURN_INT(OTEL_ERROR_MSG_ENOMEM("logger configurator"));

#  ifndef OTELC_USE_MULTIPLE_PROCESSORS
	/* This build hands exactly one processor to the provider. */
	processors.resize(1);
#  endif
	auto context_maybe = otel::make_unique_nothrow<otel_sdk_logs::LoggerContext>(std::move(processors), std::move(resource), std::move(logger_configurator), log_record_limits);
	if (OTEL_NULL(context_maybe))
		OTEL_LOGGER_RETURN_INT("Unable to create OpenTelemetry logger context");
	auto provider_maybe = otel::make_shared_nothrow<otel_sdk_logs::LoggerProvider>(std::move(context_maybe));
#else
	if (rc > 0)
		OTEL_LOGGER_RETURN_INT("Log record limits are not supported by this OpenTelemetry library version");

#  ifdef OTELC_USE_MULTIPLE_PROCESSORS
	auto provider_maybe = otel::make_shared_nothrow<otel_sdk_logs::LoggerProvider>(std::move(processors), std::move(resource));
#  else
	auto provider_maybe = otel::make_shared_nothrow<otel_sdk_logs::LoggerProvider>(std::move(processors[0]), std::move(resource));
#  endif
#endif /* OTELCPP_VERSION_GE(1, 28) */

	if (OTEL_NULL(provider_maybe))
		OTEL_LOGGER_RETURN_INT("Unable to create OpenTelemetry logger provider");

	provider = std::move(provider_maybe);

	OTELC_RETURN_INT(OTELC_RET_OK);
}

/*
 * Local variables:
 *  c-indent-level: 8
 *  c-basic-offset: 8
 * End:
 *
 * vi: noexpandtab shiftwidth=8 tabstop=8
 */
