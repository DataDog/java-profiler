---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 01:02:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 10 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 42 |
| Sample Rate | 0.70/sec |
| Health Score | 44% |
| Threads | 12 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797487132 64
1797487137 64
1797487142 64
1797487147 64
1797487152 64
1797487157 64
1797487162 64
1797487167 64
1797487172 64
1797487177 64
1797487182 64
1797487187 64
1797487192 64
1797487197 64
1797487202 64
1797487207 64
1797487212 64
1797487217 64
1797487223 64
1797487228 64
```
</details>

---

