---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-23 00:06:50 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 77 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 7 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 68-77 cores)</summary>

```
1798002160 77
1798002165 77
1798002170 77
1798002175 77
1798002180 77
1798002185 77
1798002190 77
1798002195 77
1798002200 77
1798002205 77
1798002210 77
1798002215 77
1798002220 77
1798002225 77
1798002230 77
1798002235 77
1798002240 77
1798002245 77
1798002250 68
1798002255 68
```
</details>

---

