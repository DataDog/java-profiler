---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 05:54:13 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 36-46 cores)</summary>

```
1796986213 41
1796986218 41
1796986223 41
1796986228 41
1796986233 41
1796986238 41
1796986243 41
1796986248 41
1796986253 41
1796986258 46
1796986263 46
1796986268 46
1796986273 46
1796986278 41
1796986283 41
1796986288 41
1796986293 41
1796986298 36
1796986303 36
1796986308 36
```
</details>

---

