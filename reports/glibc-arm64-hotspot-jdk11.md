---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 20:19:25 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 10 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797470178 30
1797470183 30
1797470188 30
1797470193 30
1797470198 30
1797470203 30
1797470208 30
1797470213 30
1797470218 30
1797470223 30
1797470228 30
1797470233 30
1797470238 30
1797470243 30
1797470248 30
1797470253 30
1797470258 30
1797470263 30
1797470268 30
1797470273 30
```
</details>

---

