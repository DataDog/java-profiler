---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 05:53:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 50 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 11 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 11 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (6 unique values: 50-68 cores)</summary>

```
1796986178 50
1796986183 50
1796986188 50
1796986193 50
1796986198 59
1796986203 59
1796986208 59
1796986213 59
1796986218 59
1796986223 59
1796986228 59
1796986233 59
1796986238 57
1796986243 57
1796986248 57
1796986253 57
1796986258 57
1796986263 66
1796986268 66
1796986273 66
```
</details>

---

