---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 09:47:10 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797864138 64
1797864143 64
1797864148 64
1797864153 64
1797864158 64
1797864163 64
1797864168 64
1797864173 64
1797864178 64
1797864183 64
1797864188 64
1797864193 64
1797864198 64
1797864203 64
1797864208 64
1797864213 64
1797864218 64
1797864223 64
1797864228 64
1797864233 64
```
</details>

---

