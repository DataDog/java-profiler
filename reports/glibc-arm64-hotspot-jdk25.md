---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 07:27:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 55 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 12 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 55-64 cores)</summary>

```
1797510279 55
1797510284 55
1797510289 55
1797510295 55
1797510300 55
1797510305 55
1797510310 55
1797510315 55
1797510320 55
1797510325 55
1797510330 55
1797510335 55
1797510340 59
1797510345 59
1797510350 64
1797510355 64
1797510360 59
1797510365 59
1797510370 59
1797510376 59
```
</details>

---

