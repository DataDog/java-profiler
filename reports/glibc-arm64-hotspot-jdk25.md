---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-11-30 09:17:41 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 10 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 7 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 30-35 cores)</summary>

```
1796047996 30
1796048001 30
1796048006 30
1796048011 30
1796048016 30
1796048021 30
1796048026 30
1796048031 30
1796048036 30
1796048041 30
1796048046 30
1796048051 30
1796048056 30
1796048061 30
1796048066 35
1796048071 35
1796048076 30
1796048081 30
1796048086 30
1796048091 30
```
</details>

---

