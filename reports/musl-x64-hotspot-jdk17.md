---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 17:27:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 83-94 cores)</summary>

```
1797286973 85
1797286978 85
1797286983 85
1797286988 85
1797286993 85
1797286998 94
1797287003 94
1797287008 94
1797287013 85
1797287018 85
1797287023 85
1797287028 85
1797287033 85
1797287038 85
1797287043 85
1797287048 85
1797287053 85
1797287058 85
1797287063 85
1797287068 85
```
</details>

---

