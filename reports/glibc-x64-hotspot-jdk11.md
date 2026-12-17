---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 01:02:53 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 8 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797487138 32
1797487143 32
1797487148 32
1797487153 32
1797487158 32
1797487163 32
1797487168 32
1797487173 32
1797487178 32
1797487183 32
1797487188 32
1797487193 32
1797487198 32
1797487203 32
1797487208 32
1797487213 32
1797487218 32
1797487223 32
1797487228 32
1797487233 32
```
</details>

---

