---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 04:37:04 EST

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
| CPU Cores (start) | 79 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 10 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 70-87 cores)</summary>

```
1797500001 79
1797500006 79
1797500011 79
1797500016 79
1797500021 79
1797500026 79
1797500031 79
1797500036 79
1797500041 79
1797500046 79
1797500051 79
1797500056 70
1797500061 70
1797500066 87
1797500071 87
1797500076 87
1797500081 87
1797500086 87
1797500091 87
1797500096 87
```
</details>

---

